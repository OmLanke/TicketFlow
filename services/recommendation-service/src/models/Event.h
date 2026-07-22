#pragma once
#include <string>
#include <vector>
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

    static Event fromJson(const json& j) {
        Event e;
        if (j.contains("id")) e.id = j["id"].get<std::string>();
        else if (j.contains("eventId")) e.id = j["eventId"].get<std::string>();
        e.title = j.value("title", "");
        e.description = j.value("description", "");
        e.category = j.value("category", "");
        if (j.contains("tags")) e.tags = j["tags"].get<std::vector<std::string>>();
        e.venue = j.value("venue", "");
        e.city = j.value("city", "");
        e.date = j.value("date", "");
        e.popularityScore = j.value("popularityScore", 0.0);
        e.status = j.value("status", "active");
        e.imageUrl = j.value("imageUrl", "");
        return e;
    }

    json toJson() const {
        return {{"id", id}, {"title", title}, {"description", description}, {"category", category},
            {"tags", tags}, {"venue", venue}, {"city", city}, {"date", date},
            {"popularityScore", popularityScore}, {"status", status}, {"imageUrl", imageUrl}};
    }
};
