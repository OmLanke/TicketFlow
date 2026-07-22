#include "Levenshtein.h"
#include <algorithm>
#include <cctype>
#include <ranges>
#include <numeric>

std::string toLowerStr(std::string_view s) {
    std::string r;
    r.reserve(s.size());
    std::ranges::transform(s, std::back_inserter(r), [](unsigned char c) {
        return std::tolower(c);
    });
    return r;
}

size_t Levenshtein::distance(std::string_view a, std::string_view b) {
    auto s1 = toLowerStr(a);
    auto s2 = toLowerStr(b);
    
    size_t m = s1.size();
    size_t n = s2.size();
    
    std::vector<size_t> prev(n + 1);
    std::vector<size_t> curr(n + 1);
    
    std::iota(prev.begin(), prev.end(), 0);
    
    for (size_t i = 1; i <= m; ++i) {
        curr[0] = i;
        for (size_t j = 1; j <= n; ++j) {
            auto cost = (s1[i - 1] == s2[j - 1]) ? 0 : 1;
            curr[j] = std::min({
                prev[j] + 1,        // deletion
                curr[j - 1] + 1,    // insertion
                prev[j - 1] + cost  // substitution
            });
        }
        std::swap(prev, curr);
    }
    
    return prev[n];
}

size_t Levenshtein::distance(std::string_view a, std::string_view b, size_t maxDist) {
    auto s1 = toLowerStr(a);
    auto s2 = toLowerStr(b);
    
    size_t m = s1.size();
    size_t n = s2.size();
    
    if (std::abs(static_cast<long>(m) - static_cast<long>(n)) > static_cast<long>(maxDist)) {
        return maxDist + 1;
    }
    
    std::vector<size_t> prev(n + 1);
    std::vector<size_t> curr(n + 1);
    
    std::iota(prev.begin(), prev.end(), 0);
    
    for (size_t i = 1; i <= m; ++i) {
        curr[0] = i;
        size_t minInRow = curr[0];
        
        for (size_t j = 1; j <= n; ++j) {
            auto cost = (s1[i - 1] == s2[j - 1]) ? 0 : 1;
            curr[j] = std::min({
                prev[j] + 1,
                curr[j - 1] + 1,
                prev[j - 1] + cost
            });
            minInRow = std::min(minInRow, curr[j]);
        }
        
        if (minInRow > maxDist) {
            return maxDist + 1;
        }
        
        std::swap(prev, curr);
    }
    
    return prev[n];
}

std::vector<std::pair<std::string, size_t>> Levenshtein::getCorrections(
    std::string_view term,
    const std::vector<std::string>& dictionary,
    size_t maxResults, size_t maxDist) {
    
    std::vector<std::pair<std::string, size_t>> results;
    
    for (const auto& word : dictionary) {
        auto dist = distance(term, word, maxDist);
        if (dist <= maxDist) {
            results.emplace_back(word, dist);
        }
    }
    
    std::ranges::sort(results, [](const auto& a, const auto& b) {
        return a.second < b.second;
    });
    
    if (results.size() > maxResults) results.resize(maxResults);
    return results;
}

double Levenshtein::normalizedSimilarity(std::string_view a, std::string_view b) {
    auto maxLen = std::max(a.size(), b.size());
    if (maxLen == 0) return 1.0;
    auto dist = distance(a, b);
    return 1.0 - static_cast<double>(dist) / static_cast<double>(maxLen);
}
