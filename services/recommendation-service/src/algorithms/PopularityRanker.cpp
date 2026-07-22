#include "PopularityRanker.h"
#include "../algorithms/SimilarityCalculator.h"
#include <algorithm>
#include <ranges>

std::vector<Recommendation> PopularityRanker::rank(const std::vector<Event>& events, size_t limit) {
    std::vector<Recommendation> recs;
    recs.reserve(events.size());

    for (const auto& event : events) {
        if (event.status != "active" && event.status != "published") continue;

        Recommendation rec;
        rec.event = event;
        rec.popularityScore = event.popularityScore;
        rec.score = event.popularityScore;
        rec.reason = "popular";
        recs.push_back(rec);
    }

    std::ranges::sort(recs, [](const Recommendation& a, const Recommendation& b) {
        return a.score > b.score;
    });

    if (recs.size() > limit) recs.resize(limit);
    return recs;
}

std::vector<Recommendation> PopularityRanker::getTrending(
    const std::vector<Event>& events,
    const std::vector<Interaction>& recentInteractions,
    size_t limit) {

    std::vector<Recommendation> recs;
    recs.reserve(events.size());

    for (const auto& event : events) {
        if (event.status != "active" && event.status != "published") continue;

        Recommendation rec;
        rec.event = event;
        rec.popularityScore = event.popularityScore;
        rec.score = computeTrendingScore(event, recentInteractions);
        rec.reason = "trending";
        recs.push_back(rec);
    }

    std::ranges::sort(recs, [](const Recommendation& a, const Recommendation& b) {
        return a.score > b.score;
    });

    if (recs.size() > limit) recs.resize(limit);
    return recs;
}

std::vector<Recommendation> PopularityRanker::rankByCategory(
    const std::vector<Event>& events,
    const std::string& category,
    size_t limit) {

    std::vector<Recommendation> recs;
    for (const auto& event : events) {
        if (event.category != category) continue;
        if (event.status != "active" && event.status != "published") continue;

        Recommendation rec;
        rec.event = event;
        rec.popularityScore = event.popularityScore;
        rec.score = event.popularityScore;
        rec.reason = "category_popular";
        recs.push_back(rec);
    }

    std::ranges::sort(recs, [](const Recommendation& a, const Recommendation& b) {
        return a.score > b.score;
    });

    if (recs.size() > limit) recs.resize(limit);
    return recs;
}

double PopularityRanker::computeTrendingScore(
    const Event& event,
    const std::vector<Interaction>& recentInteractions) const {

    size_t recentCount = 0;
    auto cutoff = std::chrono::system_clock::now() - std::chrono::hours(24);

    for (const auto& interaction : recentInteractions) {
        if (interaction.eventId == event.id && interaction.timestamp >= cutoff) {
            recentCount++;
        }
    }

    return event.popularityScore * 0.6 + std::min(static_cast<double>(recentCount), 100.0) * 0.4;
}
