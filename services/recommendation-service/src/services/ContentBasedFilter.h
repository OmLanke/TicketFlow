#pragma once
#include "../models/Event.h"
#include "../models/Recommendation.h"
#include "../models/UserProfile.h"
#include "../algorithms/SimilarityCalculator.h"
#include <unordered_map>
#include <set>
#include <string>
#include <vector>
#include <shared_mutex>
#include <cmath>

class ContentBasedFilter {
public:
    void buildIndex(const std::vector<Event>& events);
    std::vector<Recommendation> recommend(const UserProfile& profile,
                                           const std::vector<Event>& candidates,
                                           size_t limit = 20);
    std::vector<Recommendation> findSimilar(const std::string& eventId,
                                              const std::vector<Event>& candidates,
                                              size_t limit = 10);
    std::unordered_map<std::string, double> computeTfIdf(const Event& event);

private:
    std::vector<std::string> extractFeatures(const Event& event);
    std::unordered_map<std::string, double> computeIdf(const std::vector<Event>& events);
    double computeContentScore(const Event& candidate, const UserProfile& profile);

    std::unordered_map<std::string, double> idf_;
    std::unordered_map<std::string, std::vector<double>> eventVectors_;
    std::vector<std::string> featureVocab_;
    std::unordered_map<std::string, Event> eventMap_;
    mutable std::shared_mutex mutex_;
};
