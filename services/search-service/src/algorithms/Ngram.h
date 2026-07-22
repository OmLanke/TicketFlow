#pragma once
#include <string>
#include <string_view>
#include <vector>
#include <unordered_set>
#include <utility>

class Ngram {
public:
    static std::unordered_set<std::string> generateNgrams(std::string_view word, size_t n = 3);
    static double similarity(std::string_view a, std::string_view b, size_t n = 3);
    static std::vector<std::pair<std::string, double>> findSimilar(
        std::string_view word,
        const std::vector<std::string>& dictionary,
        double threshold = 0.3,
        size_t maxResults = 10,
        size_t n = 3);
};
