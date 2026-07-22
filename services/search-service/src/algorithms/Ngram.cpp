#include "Ngram.h"
#include <algorithm>
#include <cctype>
#include <ranges>

std::string toLower(std::string_view s) {
    std::string r;
    r.reserve(s.size());
    std::ranges::transform(s, std::back_inserter(r), [](unsigned char c) {
        return std::tolower(c);
    });
    return r;
}

std::unordered_set<std::string> Ngram::generateNgrams(std::string_view word, size_t n) {
    std::unordered_set<std::string> ngrams;
    auto lower = toLower(word);
    
    if (lower.size() < n) {
        ngrams.insert(lower);
        return ngrams;
    }
    
    for (size_t i = 0; i + n <= lower.size(); ++i) {
        ngrams.insert(lower.substr(i, n));
    }
    
    return ngrams;
}

double Ngram::similarity(std::string_view a, std::string_view b, size_t n) {
    auto ngramsA = generateNgrams(a, n);
    auto ngramsB = generateNgrams(b, n);
    
    if (ngramsA.empty() && ngramsB.empty()) return 1.0;
    
    size_t intersection = 0;
    for (const auto& ng : ngramsA) {
        if (ngramsB.contains(ng)) ++intersection;
    }
    
    size_t union_ = ngramsA.size() + ngramsB.size() - intersection;
    
    return union_ == 0 ? 0.0 : static_cast<double>(intersection) / static_cast<double>(union_);
}

std::vector<std::pair<std::string, double>> Ngram::findSimilar(
    std::string_view word,
    const std::vector<std::string>& dictionary,
    double threshold, size_t maxResults, size_t n) {
    
    std::vector<std::pair<std::string, double>> results;
    
    for (const auto& entry : dictionary) {
        auto sim = similarity(word, entry, n);
        if (sim >= threshold) {
            results.emplace_back(entry, sim);
        }
    }
    
    std::ranges::sort(results, [](const auto& a, const auto& b) {
        return a.second > b.second;
    });
    
    if (results.size() > maxResults) results.resize(maxResults);
    return results;
}
