#include "CollaborativeFilter.h"
#include "../utils/Logger.h"
#include <algorithm>
#include <cmath>
#include <ranges>

void CollaborativeFilter::recordInteraction(const Interaction& interaction) {
    std::unique_lock lock(mutex_);
    userEventMatrix_[interaction.userId][interaction.eventId] += interaction.weight;
}

std::vector<double> CollaborativeFilter::userVector(
    const std::string& userId,
    const std::vector<std::string>& allEvents) const {
    std::vector<double> vec;
    vec.reserve(allEvents.size());

    auto it = userEventMatrix_.find(userId);
    if (it == userEventMatrix_.end()) {
        return std::vector<double>(allEvents.size(), 0.0);
    }

    for (const auto& eventId : allEvents) {
        auto eit = it->second.find(eventId);
        vec.push_back(eit != it->second.end() ? eit->second : 0.0);
    }

    return vec;
}

double CollaborativeFilter::computeSimilarity(
    const std::unordered_map<std::string, double>& user1,
    const std::unordered_map<std::string, double>& user2) const {
    std::set<std::string> allKeys;
    for (const auto& [k, _] : user1) allKeys.insert(k);
    for (const auto& [k, _] : user2) allKeys.insert(k);

    std::vector<double> v1, v2;
    v1.reserve(allKeys.size());
    v2.reserve(allKeys.size());

    for (const auto& key : allKeys) {
        v1.push_back(user1.contains(key) ? user1.at(key) : 0.0);
        v2.push_back(user2.contains(key) ? user2.at(key) : 0.0);
    }

    return SimilarityCalculator::cosineSimilarity(v1, v2);
}

std::vector<std::pair<std::string, double>> CollaborativeFilter::findSimilarUsers(
    const std::string& userId, size_t limit) {
    {
        std::shared_lock lock(mutex_);
        auto cacheIt = userSimilarityCache_.find(userId);
        if (cacheIt != userSimilarityCache_.end()) return cacheIt->second;
    }

    std::vector<std::pair<std::string, double>> similarities;
    {
        std::shared_lock lock(mutex_);
        auto it = userEventMatrix_.find(userId);
        if (it == userEventMatrix_.end()) return {};

        for (const auto& [otherId, _] : userEventMatrix_) {
            if (otherId == userId) continue;
            double sim = computeSimilarity(it->second, userEventMatrix_.at(otherId));
            if (sim > 0.0) {
                similarities.emplace_back(otherId, sim);
            }
        }
    }

    std::ranges::sort(similarities, [](const auto& a, const auto& b) {
        return a.second > b.second;
    });

    if (similarities.size() > limit) similarities.resize(limit);

    {
        std::unique_lock lock(mutex_);
        userSimilarityCache_[userId] = similarities;
    }

    return similarities;
}

void CollaborativeFilter::buildMatrix(const std::vector<Interaction>& interactions) {
    std::unique_lock lock(mutex_);
    userEventMatrix_.clear();
    userSimilarityCache_.clear();

    for (const auto& interaction : interactions) {
        userEventMatrix_[interaction.userId][interaction.eventId] += interaction.weight;
    }

    Logger::info("Collaborative filter matrix built", {
        {"users", userEventMatrix_.size()}
    });
}

std::vector<Recommendation> CollaborativeFilter::recommend(
    const std::string& userId,
    const std::vector<Event>& candidates,
    const std::vector<Interaction>& allInteractions,
    size_t limit) {

    auto similarUsers = findSimilarUsers(userId, 10);

    std::shared_lock lock(mutex_);

    std::unordered_map<std::string, double> eventScores;
    std::unordered_map<std::string, std::string> eventReason;

    auto userIt = userEventMatrix_.find(userId);
    const auto& userEvents = userIt != userEventMatrix_.end() ? userIt->second : std::unordered_map<std::string, double>();

    for (const auto& [similarUserId, similarity] : similarUsers) {
        auto otherIt = userEventMatrix_.find(similarUserId);
        if (otherIt == userEventMatrix_.end()) continue;

        for (const auto& [eventId, weight] : otherIt->second) {
            if (userEvents.contains(eventId)) continue;
            eventScores[eventId] += similarity * weight;
        }
    }

    std::vector<Recommendation> recs;
    for (const auto& event : candidates) {
        auto it = eventScores.find(event.id);
        if (it == eventScores.end()) continue;

        Recommendation rec;
        rec.event = event;
        rec.collaborativeScore = it->second;
        rec.score = rec.collaborativeScore;
        rec.reason = "similar_users";
        recs.push_back(rec);
    }

    std::ranges::sort(recs, [](const Recommendation& a, const Recommendation& b) {
        return a.score > b.score;
    });

    if (recs.size() > limit) recs.resize(limit);
    return recs;
}
