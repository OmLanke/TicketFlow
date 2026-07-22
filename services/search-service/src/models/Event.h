#pragma once
#include <string>
#include <vector>
#include <chrono>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

struct Event {
    std::string id;
    std::string title;
    std::string description;
    std::string category;
    std::vector<std::string> tags;
    std::string venue;
    std::string city;
    std::string date;
    double popularityScore{0.0};
    std::string status;
    std::string imageUrl;
    std::chrono::system_clock::time_point updatedAt;

    static Event fromJson(const json& j) {
        Event e;
        if (j.contains("id")) e.id = j["id"].get<std::string>();
        if (j.contains("eventId")) e.id = j["eventId"].get<std::string>();
        if (j.contains("title")) e.title = j["title"].get<std::string>();
        if (j.contains("description")) e.description = j["description"].get<std::string>();
        if (j.contains("category")) e.category = j["category"].get<std::string>();
        if (j.contains("tags")) e.tags = j["tags"].get<std::vector<std::string>>();
        if (j.contains("venue")) e.venue = j["venue"].get<std::string>();
        if (j.contains("city")) e.city = j["city"].get<std::string>();
        if (j.contains("date")) e.date = j["date"].get<std::string>();
        if (j.contains("popularityScore")) e.popularityScore = j["popularityScore"].get<double>();
        if (j.contains("status")) e.status = j["status"].get<std::string>();
        if (j.contains("imageUrl")) e.imageUrl = j["imageUrl"].get<std::string>();
        return e;
    }

    json toJson() const {
        return {
            {"id", id},
            {"title", title},
            {"description", description},
            {"category", category},
            {"tags", tags},
            {"venue", venue},
            {"city", city},
            {"date", date},
            {"popularityScore", popularityScore},
            {"status", status},
            {"imageUrl", imageUrl}
        };
    }
};
