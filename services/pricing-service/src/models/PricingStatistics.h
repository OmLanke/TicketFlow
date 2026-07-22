#pragma once
#include <string>
#include <chrono>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

struct PricingStatistics {
    std::string eventId;
    int totalBookings{0};
    int totalCapacity{0};
    double demandRatio{0.0};
    double averagePrice{0.0};
    double popularityScore{0.0};
    std::chrono::system_clock::time_point eventDate;

    json toJson() const {
        return {
            {"eventId", eventId},
            {"totalBookings", totalBookings},
            {"totalCapacity", totalCapacity},
            {"demandRatio", demandRatio},
            {"averagePrice", averagePrice},
            {"popularityScore", popularityScore}
        };
    }
};
