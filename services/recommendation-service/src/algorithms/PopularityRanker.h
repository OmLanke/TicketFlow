#pragma once
#include "../models/Event.h"
#include "../models/Recommendation.h"
#include "../models/Interaction.h"
#include <vector>
#include <chrono>
#include <string>

class PopularityRanker {
public:
    std::vector<Recommendation> rank(const std::vector<Event>& events, size_t limit = 20);

    std::vector<Recommendation> getTrending(const std::vector<Event>& events,
                                              const std::vector<Interaction>& recentInteractions,
                                              size_t limit = 20);

    std::vector<Recommendation> rankByCategory(const std::vector<Event>& events,
                                                 const std::string& category,
                                                 size_t limit = 20);

private:
    double computeTrendingScore(const Event& event,
                                 const std::vector<Interaction>& recentInteractions) const;
};
