#include "HybridRanker.h"
#include "SimilarityCalculator.h"
#include <algorithm>
#include <cmath>
#include <unordered_set>

HybridRanker::HybridRanker(double weightPopularity, double weightContent, double weightCollaborative)
    : weightPopularity_(weightPopularity), weightContent_(weightContent), weightCollaborative_(weightCollaborative) {}

std::vector<double> HybridRanker::normalizeScores(const std::vector<double>& scores) {
    return SimilarityCalculator::normalize(scores);
}

double HybridRanker::computeEventSimilarity(const Event& a, const Event& b, ContentBasedFilter& contentFilter) {
    std::set<std::string> featuresA, featuresB;
    featuresA.insert(a.category);
    featuresB.insert(b.category);
    featuresA.insert(a.tags.begin(), a.tags.end());
    featuresB.insert(b.tags.begin(), b.tags.end());
    featuresA.insert(a.city);
    featuresB.insert(b.city);

    return SimilarityCalculator::jaccardSimilarity(featuresA, featuresB);
}

double HybridRanker::mmrScore(double relevance, double maxSimilarity, double lambda) {
    return lambda * relevance - (1.0 - lambda) * maxSimilarity;
}

std::vector<Recommendation> HybridRanker::rank(
    const std::string& userId,
    const std::vector<Event>& events,
    const UserProfile& profile,
    const std::vector<Interaction>& interactions,
    ContentBasedFilter& contentFilter,
    CollaborativeFilter& collabFilter,
    PopularityRanker& popularityRanker,
    size_t limit) {

    auto popRecs = popularityRanker.rank(events, events.size());
    auto contentRecs = contentFilter.recommend(profile, events, events.size());
    auto collabRecs = collabFilter.recommend(userId, events, interactions, events.size());

    std::unordered_map<std::string, std::pair<double, int>> merged;

    for (const auto& rec : popRecs) {
        merged[rec.event.id].first += rec.score * weightPopularity_;
        merged[rec.event.id].second++;
    }
    for (const auto& rec : contentRecs) {
        merged[rec.event.id].first += rec.score * weightContent_;
        merged[rec.event.id].second++;
    }
    for (const auto& rec : collabRecs) {
        merged[rec.event.id].first += rec.score * weightCollaborative_;
        merged[rec.event.id].second++;
    }

    std::vector<Recommendation> results;
    results.reserve(merged.size());

    for (const auto& event : events) {
        auto it = merged.find(event.id);
        if (it == merged.end() || it->second.second == 0) continue;

        Recommendation rec;
        rec.event = event;
        rec.score = it->second.first / it->second.second;

        for (const auto& pr : popRecs) if (pr.event.id == event.id) rec.popularityScore = pr.score;
        for (const auto& cr : contentRecs) if (cr.event.id == event.id) rec.contentScore = cr.score;
        for (const auto& cr : collabRecs) if (cr.event.id == event.id) rec.collaborativeScore = cr.score;

        if (rec.popularityScore >= rec.contentScore && rec.popularityScore >= rec.collaborativeScore)
            rec.reason = "popular";
        else if (rec.contentScore >= rec.collaborativeScore)
            rec.reason = "content_match";
        else
            rec.reason = "similar_users";

        results.push_back(std::move(rec));
    }

    std::ranges::sort(results, [](const Recommendation& a, const Recommendation& b) {
        return a.score > b.score;
    });

    if (results.size() > limit) results.resize(limit);
    return results;
}

std::vector<Recommendation> HybridRanker::rankWithDiversity(
    const std::string& userId,
    const std::vector<Event>& events,
    const UserProfile& profile,
    const std::vector<Interaction>& interactions,
    ContentBasedFilter& contentFilter,
    CollaborativeFilter& collabFilter,
    PopularityRanker& popularityRanker,
    size_t limit,
    double diversityFactor) {

    auto ranked = rank(userId, events, profile, interactions, contentFilter, collabFilter, popularityRanker, events.size());
    if (ranked.empty()) return {};

    std::vector<double> scores;
    scores.reserve(ranked.size());
    for (const auto& r : ranked) scores.push_back(r.score);
    scores = normalizeScores(scores);

    for (size_t i = 0; i < ranked.size(); ++i) {
        ranked[i].score = scores[i];
    }

    std::vector<Recommendation> diverse;
    diverse.push_back(std::move(ranked[0]));
    ranked.erase(ranked.begin());

    while (diverse.size() < limit && !ranked.empty()) {
        size_t bestIdx = 0;
        double bestScore = -std::numeric_limits<double>::max();

        for (size_t i = 0; i < ranked.size(); ++i) {
            double maxSim = 0.0;
            for (const auto& selected : diverse) {
                double sim = computeEventSimilarity(ranked[i].event, selected.event, contentFilter);
                maxSim = std::max(maxSim, sim);
            }

            double mmr = mmrScore(ranked[i].score, maxSim, diversityFactor);
            if (mmr > bestScore) {
                bestScore = mmr;
                bestIdx = i;
            }
        }

        diverse.push_back(std::move(ranked[bestIdx]));
        ranked.erase(ranked.begin() + static_cast<ptrdiff_t>(bestIdx));
    }

    return diverse;
}
