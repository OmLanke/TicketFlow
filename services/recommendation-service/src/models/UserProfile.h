#pragma once
#include <string>
#include <vector>
#include <chrono>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

struct UserProfile {
    std::string userId;
    std::string preferredCategory;
    std::vector<std::string> preferredTags;
    std::vector<std::string> bookedEventIds;
    std::vector<std::string> searchedQueries;
    std::vector<std::string> searchedCategories;
    std::chrono::system_clock::time_point lastActive;

    json toJson() const {
        return {{"userId", userId}, {"preferredCategory", preferredCategory},
            {"preferredTags", preferredTags}, {"bookedEventIds", bookedEventIds},
            {"searchedQueries", searchedQueries}, {"searchedCategories", searchedCategories}};
    }
};
