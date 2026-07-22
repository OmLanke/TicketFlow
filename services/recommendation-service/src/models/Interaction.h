#pragma once
#include <string>
#include <chrono>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

struct Interaction {
    std::string userId;
    std::string eventId;
    std::string interactionType;
    double weight{1.0};
    std::chrono::system_clock::time_point timestamp;

    static Interaction fromJson(const json& j) {
        Interaction i;
        i.userId = j.value("userId", "");
        i.eventId = j.value("eventId", "");
        i.interactionType = j.value("interactionType", "view");
        i.weight = j.value("weight", 1.0);
        return i;
    }
};
