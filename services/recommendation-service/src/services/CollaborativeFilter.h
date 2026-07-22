#pragma once
#include "../models/Interaction.h"
#include "../models/Event.h"
#include "../models/Recommendation.h"
#include "../algorithms/SimilarityCalculator.h"
#include <unordered_map>
#include <string>
#include <vector>
#include <shared_mutex>

class CollaborativeFilter {
public:
    void recordInteraction(const Interaction& interaction);
    std::vector<std::pair<std::string, double>> findSimilarUsers(const std::string& userId, size_t limit = 10);
    std::vector<Recommendation> recommend(const std::string& userId,
                                           const std::vector<Event>& candidates,
                                           const std::vector<Interaction>& allInteractions,
                                           size_t limit = 20);
    void buildMatrix(const std::vector<Interaction>& interactions);

private:
    std::unordered_map<std::string, std::unordered_map<std::string, double>> userEventMatrix_;
    std::unordered_map<std::string, std::vector<std::pair<std::string, double>>> userSimilarityCache_;
    mutable std::shared_mutex mutex_;

    std::vector<double> userVector(const std::string& userId,
                                    const std::vector<std::string>& allEvents) const;
    double computeSimilarity(const std::unordered_map<std::string, double>& user1,
                              const std::unordered_map<std::string, double>& user2) const;
};
