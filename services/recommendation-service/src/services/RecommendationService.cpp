#include "RecommendationService.h"
#include "../utils/Logger.h"
#include "../utils/Metrics.h"
#include "../utils/Tracer.h"
#include <algorithm>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <ranges>

RecommendationService::RecommendationService(std::shared_ptr<RecommendationRepository> repo)
    : repo_(std::move(repo)) {
    auto& cfg = Config::instance();
    contentFilter_ = std::make_unique<ContentBasedFilter>();
    collabFilter_ = std::make_unique<CollaborativeFilter>();
    popularityRanker_ = std::make_unique<PopularityRanker>();
    hybridRanker_ = std::make_unique<HybridRanker>(
        cfg.hybridWeightPopularity, cfg.hybridWeightContent, cfg.hybridWeightCollaborative);
}

bool RecommendationService::isPersonalized(const std::string& userId) {
    return !userId.empty() && userId != "anonymous";
}

UserProfile RecommendationService::buildProfile(const std::string& userId) {
    auto profile = repo_->getUserProfile(userId);
    if (profile) return *profile;

    UserProfile up;
    up.userId = userId;
    up.lastActive = std::chrono::system_clock::now();
    return up;
}

std::vector<Event> RecommendationService::loadActiveEvents() {
    return repo_->getAllEvents();
}

std::vector<Interaction> RecommendationService::loadAllInteractions() {
    return repo_->getAllInteractions();
}

RecommendationList RecommendationService::getPersonalizedRecommendations(const std::string& userId, size_t limit) {
    Tracer::Span span;

    auto cached = repo_->getCachedRecommendation(userId);
    if (cached) {
        Metrics::instance().setCacheHit(true);
        RecommendationList list;
        list.userId = userId;
        auto j = json::parse(*cached);
        if (j.contains("recommendations")) {
            for (const auto& r : j["recommendations"]) {
                Recommendation rec;
                rec.event = Event::fromJson(r);
                rec.score = r.value("score", 0.0);
                rec.reason = r.value("reason", "");
                list.recommendations.push_back(rec);
            }
        }
        return list;
    }
    Metrics::instance().setCacheHit(false);

    auto events = loadActiveEvents();
    auto profile = buildProfile(userId);
    auto interactions = loadAllInteractions();

    auto recs = hybridRanker_->rankWithDiversity(
        userId, events, profile, interactions,
        *contentFilter_, *collabFilter_, *popularityRanker_, limit);

    RecommendationList list;
    list.userId = userId;
    list.recommendations = std::move(recs);

    auto now = std::chrono::system_clock::now();
    auto tt = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::gmtime(&tt), "%Y-%m-%dT%H:%M:%SZ");
    list.generatedAt = ss.str();

    repo_->cacheRecommendation(userId, list.toJson().dump(), Config::instance().recommendationCacheTtl);

    Metrics::instance().incrementRecommendations("personalized");

    Logger::info("Personalized recommendations", {
        {"userId", userId},
        {"count", list.recommendations.size()}
    });

    return list;
}

RecommendationList RecommendationService::getTrendingRecommendations(size_t limit) {
    Tracer::Span span;

    auto events = loadActiveEvents();
    auto interactions = loadAllInteractions();

    auto recs = popularityRanker_->getTrending(events, interactions, limit);

    RecommendationList list;
    list.userId = "";
    list.recommendations = std::move(recs);

    auto now = std::chrono::system_clock::now();
    auto tt = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::gmtime(&tt), "%Y-%m-%dT%H:%M:%SZ");
    list.generatedAt = ss.str();

    Metrics::instance().incrementRecommendations("trending");

    Logger::info("Trending recommendations", {{"count", list.recommendations.size()}});
    return list;
}

RecommendationList RecommendationService::getSimilarEvents(const std::string& eventId, size_t limit) {
    Tracer::Span span;

    auto events = loadActiveEvents();
    auto recs = contentFilter_->findSimilar(eventId, events, limit);

    RecommendationList list;
    list.userId = "";
    list.recommendations = std::move(recs);

    auto now = std::chrono::system_clock::now();
    auto tt = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::gmtime(&tt), "%Y-%m-%dT%H:%M:%SZ");
    list.generatedAt = ss.str();

    Metrics::instance().incrementRecommendations("similar");

    Logger::info("Similar events", {{"eventId", eventId}, {"count", list.recommendations.size()}});
    return list;
}

void RecommendationService::handleEventCreated(const json& eventData) {
    auto event = Event::fromJson(eventData);
    repo_->saveEvent(event);
    contentFilter_->buildIndex(loadActiveEvents());
    Logger::info("Handled event.created", {{"eventId", event.id}});
}

void RecommendationService::handleBookingConfirmed(const json& eventData) {
    std::string userId = eventData.value("userId", "");
    std::string eventId;
    if (eventData.contains("eventId")) eventId = eventData["eventId"].get<std::string>();
    else if (eventData.contains("id")) eventId = eventData["id"].get<std::string>();

    if (userId.empty() || eventId.empty()) return;

    Interaction interaction;
    interaction.userId = userId;
    interaction.eventId = eventId;
    interaction.interactionType = "booking";
    interaction.weight = 3.0;
    interaction.timestamp = std::chrono::system_clock::now();

    repo_->saveInteraction(interaction);
    collabFilter_->recordInteraction(interaction);

    auto profile = repo_->getUserProfile(userId);
    if (profile) {
        profile->bookedEventIds.push_back(eventId);
        repo_->saveUserProfile(*profile);
    }

    repo_->invalidateCache(userId);

    Logger::info("Handled booking.confirmed", {{"userId", userId}, {"eventId", eventId}});
}

void RecommendationService::handleSearchPerformed(const json& eventData) {
    std::string query = eventData.value("query", "");
    std::string userId = eventData.value("userId", "");
    if (query.empty()) return;

    Logger::info("Handled search.performed", {{"userId", userId}, {"query", query}});
}

void RecommendationService::handleUserRegistered(const json& eventData) {
    std::string userId;
    if (eventData.contains("userId")) userId = eventData["userId"].get<std::string>();
    else if (eventData.contains("id")) userId = eventData["id"].get<std::string>();
    if (userId.empty()) return;

    UserProfile profile;
    profile.userId = userId;
    profile.lastActive = std::chrono::system_clock::now();
    repo_->saveUserProfile(profile);

    Logger::info("Handled user.registered", {{"userId", userId}});
}

void RecommendationService::rebuildModels() {
    auto events = loadActiveEvents();
    contentFilter_->buildIndex(events);

    auto interactions = loadAllInteractions();
    collabFilter_->buildMatrix(interactions);

    Logger::info("Recommendation models rebuilt", {
        {"events", events.size()},
        {"interactions", interactions.size()}
    });
}
