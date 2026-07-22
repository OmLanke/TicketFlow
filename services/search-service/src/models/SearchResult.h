#pragma once
#include "Event.h"
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

struct SearchResult {
    Event event;
    double score{0.0};
    std::string highlight;
    std::vector<std::string> matchedTerms;

    json toJson() const {
        json j;
        j["event"] = event.toJson();
        j["score"] = score;
        j["highlight"] = highlight;
        j["matchedTerms"] = matchedTerms;
        return j;
    }
};

struct SearchResults {
    std::vector<SearchResult> results;
    size_t total{0};
    size_t page{0};
    size_t pageSize{20};
    std::vector<std::string> suggestions; // typo corrections

    json toJson() const {
        json j;
        j["results"] = json::array();
        for (const auto& r : results) {
            j["results"].push_back(r.toJson());
        }
        j["total"] = total;
        j["page"] = page;
        j["pageSize"] = pageSize;
        if (!suggestions.empty()) {
            j["suggestions"] = suggestions;
        }
        return j;
    }
};
