#pragma once
#include <string>
#include <chrono>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

struct PricingRule {
    std::string id;
    std::string name;
    std::string ruleType;
    std::string description;
    json configuration;
    bool active{true};
    std::chrono::system_clock::time_point createdAt;

    static PricingRule fromJson(const json& j) {
        PricingRule rule;
        rule.id = j.value("id", "");
        rule.name = j.value("name", "");
        rule.ruleType = j.value("ruleType", "");
        rule.description = j.value("description", "");
        if (j.contains("configuration")) rule.configuration = j["configuration"];
        rule.active = j.value("active", true);
        return rule;
    }

    json toJson() const {
        return {
            {"id", id},
            {"name", name},
            {"ruleType", ruleType},
            {"description", description},
            {"configuration", configuration},
            {"active", active}
        };
    }
};

struct SeatMultiplier {
    std::string seatType;
    double multiplier{1.0};

    static SeatMultiplier fromJson(const json& j) {
        return { j.value("seatType", ""), j.value("multiplier", 1.0) };
    }
};
