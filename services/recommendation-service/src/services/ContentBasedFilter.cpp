#include "ContentBasedFilter.h"
#include <algorithm>
#include <cctype>
#include <ranges>
#include <sstream>
#include <numeric>

std::vector<std::string> ContentBasedFilter::extractFeatures(const Event& event) {
    std::vector<std::string> features;
    features.push_back("cat:" + event.category);

    for (const auto& tag : event.tags) {
        features.push_back("tag:" + tag);
    }

    features.push_back("venue:" + event.venue);
    features.push_back("city:" + event.city);

    std::string lowerTitle = event.title;
    std::ranges::transform(lowerTitle, lowerTitle.begin(), [](unsigned char c) { return std::tolower(c); });
    std::stringstream ss(lowerTitle);
    std::string word;
    while (ss >> word) {
        if (word.size() > 2) features.push_back("title:" + word);
    }

    return features;
}

std::unordered_map<std::string, double> ContentBasedFilter::computeIdf(const std::vector<Event>& events) {
    std::unordered_map<std::string, size_t> df;
    size_t N = events.size();

    for (const auto& event : events) {
        auto features = extractFeatures(event);
        std::set<std::string> uniqueFeatures(features.begin(), features.end());
        for (const auto& f : uniqueFeatures) df[f]++;
    }

    std::unordered_map<std::string, double> idf;
    for (const auto& [feature, count] : df) {
        idf[feature] = std::log(static_cast<double>(N) / (1.0 + count));
    }

    return idf;
}

void ContentBasedFilter::buildIndex(const std::vector<Event>& events) {
    std::unique_lock lock(mutex_);
    eventMap_.clear();
    for (const auto& event : events) eventMap_[event.id] = event;

    idf_ = computeIdf(events);

    std::set<std::string> vocab;
    for (const auto& event : events) {
        auto features = extractFeatures(event);
        vocab.insert(features.begin(), features.end());
    }
    featureVocab_.assign(vocab.begin(), vocab.end());

    eventVectors_.clear();
    for (const auto& event : events) {
        auto features = extractFeatures(event);
        std::unordered_map<std::string, double> tf;
        for (const auto& f : features) tf[f]++;

        std::vector<double> vec;
        vec.reserve(featureVocab_.size());
        for (const auto& f : featureVocab_) {
            double tfVal = tf.contains(f) ? 1.0 + std::log(tf[f]) : 0.0;
            double idfVal = idf_.contains(f) ? idf_[f] : 0.0;
            vec.push_back(tfVal * idfVal);
        }
        eventVectors_[event.id] = vec;
    }
}

double ContentBasedFilter::computeContentScore(const Event& candidate, const UserProfile& profile) {
    double score = 0.0;

    if (!profile.preferredCategory.empty() && candidate.category == profile.preferredCategory) {
        score += 0.3;
    }

    for (const auto& tag : candidate.tags) {
        if (std::ranges::find(profile.preferredTags, tag) != profile.preferredTags.end()) {
            score += 0.2;
        }
    }

    for (const auto& cat : profile.searchedCategories) {
        if (candidate.category == cat) score += 0.1;
    }

    for (const auto& bookedId : profile.bookedEventIds) {
        auto it = eventMap_.find(bookedId);
        if (it != eventMap_.end()) {
            auto bookedFeatures = extractFeatures(it->second);
            auto candidateFeatures = extractFeatures(candidate);
            std::set<std::string> a(bookedFeatures.begin(), bookedFeatures.end());
            std::set<std::string> b(candidateFeatures.begin(), candidateFeatures.end());
            score += SimilarityCalculator::jaccardSimilarity(a, b) * 0.4;
        }
    }

    return score;
}

std::vector<Recommendation> ContentBasedFilter::recommend(const UserProfile& profile,
                                                            const std::vector<Event>& candidates,
                                                            size_t limit) {
    std::shared_lock lock(mutex_);

    std::vector<Recommendation> recs;
    for (const auto& event : candidates) {
        if (event.status != "active" && event.status != "published") continue;
        if (std::ranges::find(profile.bookedEventIds, event.id) != profile.bookedEventIds.end()) continue;

        Recommendation rec;
        rec.event = event;
        rec.contentScore = computeContentScore(event, profile);
        rec.score = rec.contentScore;
        rec.reason = "content_match";
        recs.push_back(rec);
    }

    std::ranges::sort(recs, [](const Recommendation& a, const Recommendation& b) {
        return a.score > b.score;
    });

    if (recs.size() > limit) recs.resize(limit);
    return recs;
}

std::vector<Recommendation> ContentBasedFilter::findSimilar(const std::string& eventId,
                                                              const std::vector<Event>& candidates,
                                                              size_t limit) {
    std::shared_lock lock(mutex_);

    auto targetIt = eventMap_.find(eventId);
    if (targetIt == eventMap_.end()) return {};

    std::vector<std::string> targetFeatures = extractFeatures(targetIt->second);
    std::set<std::string> targetSet(targetFeatures.begin(), targetFeatures.end());

    std::vector<Recommendation> recs;
    for (const auto& event : candidates) {
        if (event.id == eventId) continue;
        if (event.status != "active" && event.status != "published") continue;

        auto features = extractFeatures(event);
        std::set<std::string> eventSet(features.begin(), features.end());

        Recommendation rec;
        rec.event = event;
        rec.contentScore = SimilarityCalculator::jaccardSimilarity(targetSet, eventSet);
        rec.score = rec.contentScore;
        rec.reason = "similar_event";
        recs.push_back(rec);
    }

    std::ranges::sort(recs, [](const Recommendation& a, const Recommendation& b) {
        return a.score > b.score;
    });

    if (recs.size() > limit) recs.resize(limit);
    return recs;
}

std::unordered_map<std::string, double> ContentBasedFilter::computeTfIdf(const Event& event) {
    auto features = extractFeatures(event);
    std::unordered_map<std::string, double> result;

    std::unordered_map<std::string, size_t> tf;
    for (const auto& f : features) tf[f]++;

    for (const auto& [f, count] : tf) {
        double tfVal = 1.0 + std::log(static_cast<double>(count));
        double idfVal = idf_.contains(f) ? idf_.at(f) : 0.0;
        result[f] = tfVal * idfVal;
    }

    return result;
}
