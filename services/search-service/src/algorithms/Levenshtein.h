#pragma once
#include <string>
#include <string_view>
#include <vector>
#include <utility>

class Levenshtein {
public:
    static size_t distance(std::string_view a, std::string_view b);
    static size_t distance(std::string_view a, std::string_view b, size_t maxDist);
    static std::vector<std::pair<std::string, size_t>> getCorrections(
        std::string_view term,
        const std::vector<std::string>& dictionary,
        size_t maxResults = 5,
        size_t maxDist = 2);
    static double normalizedSimilarity(std::string_view a, std::string_view b);
};
