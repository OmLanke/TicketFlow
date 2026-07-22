#pragma once
#include "../models/Event.h"
#include "../models/Recommendation.h"
#include "../models/UserProfile.h"
#include "../models/Interaction.h"
#include "../services/ContentBasedFilter.h"
#include "../services/CollaborativeFilter.h"
#include "PopularityRanker.h"
#include <vector>
#include <string>

class HybridRanker {
public:
    HybridRanker(double weightPopularity, double weightContent, double weightCollaborative);

    std::vector<Recommendation> rank(
        const std::string& userId,
        const std::vector<Event>& events,
        const UserProfile& profile,
        const std::vector<Interaction>& interactions,
        ContentBasedFilter& contentFilter,
        CollaborativeFilter& collabFilter,
        PopularityRanker& popularityRanker,
        size_t limit = 20);

    std::vector<Recommendation> rankWithDiversity(
        const std::string& userId,
        const std::vector<Event>& events,
        const UserProfile& profile,
        const std::vector<Interaction>& interactions,
        ContentBasedFilter& contentFilter,
        CollaborativeFilter& collabFilter,
        PopularityRanker& popularityRanker,
        size_t limit = 20,
        double diversityFactor = 0.3);

private:
    double weightPopularity_;
    double weightContent_;
    double weightCollaborative_;

    std::vector<double> normalizeScores(const std::vector<double>& scores);
    double mmrScore(double relevance, double maxSimilarity, double lambda);
    double computeEventSimilarity(const Event& a, const Event& b, ContentBasedFilter& contentFilter);
};
