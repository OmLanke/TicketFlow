#pragma once
#include "InvertedIndex.h"
#include <string>
#include <string_view>
#include <vector>
#include <unordered_map>
#include <cmath>

struct ScoredDoc {
    std::string docId;
    double score{0.0};
};

class BM25 {
public:
    static constexpr double k1 = 1.2;
    static constexpr double b = 0.75;
    static constexpr double k2 = 100.0;

    double score(size_t termFrequency, size_t docLength,
                 double avgDocLength, size_t documentFrequency,
                 size_t totalDocuments) const;

    std::vector<ScoredDoc> rank(const std::string& query,
                                 const InvertedIndex& index,
                                 const std::unordered_map<std::string, size_t>& docLengths) const;

    std::vector<ScoredDoc> rankWithFieldBoost(const std::string& query,
                                                const InvertedIndex& index,
                                                const std::unordered_map<std::string, size_t>& docLengths,
                                                const std::unordered_map<std::string, double>& fieldBoosts) const;

private:
    std::vector<std::string> tokenize(std::string_view text) const;
    double idf(size_t documentFrequency, size_t totalDocuments) const;
};
