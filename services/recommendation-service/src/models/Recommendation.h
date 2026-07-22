#pragma once
#include "Event.h"
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

struct Recommendation {
    Event event;
    double score{0.0};
    double popularityScore{0.0};
    double contentScore{0.0};
    double collaborativeScore{0.0};
    std::string reason;

    json toJson() const {
        json j = event.toJson();
        j["score"] = score;
        j["popularityScore"] = popularityScore;
        j["contentScore"] = contentScore;
        j["collaborativeScore"] = collaborativeScore;
        j["reason"] = reason;
        return j;
    }
};

struct RecommendationList {
    std::string userId;
    std::vector<Recommendation> recommendations;
    std::string generatedAt;

    json toJson() const {
        json j;
        j["userId"] = userId;
        j["recommendations"] = json::array();
        for (const auto& r : recommendations) j["recommendations"].push_back(r.toJson());
        j["count"] = recommendations.size();
        j["generatedAt"] = generatedAt;
        return j;
    }
};
