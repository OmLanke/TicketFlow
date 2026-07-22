#include "BM25.h"
#include <algorithm>
#include <cctype>
#include <numeric>
#include <ranges>

double BM25::idf(size_t documentFrequency, size_t totalDocuments) const {
    if (documentFrequency == 0) return 0.0;
    return std::log(1.0 + (static_cast<double>(totalDocuments) - documentFrequency + 0.5)
                        / (documentFrequency + 0.5));
}

double BM25::score(size_t termFrequency, size_t docLength,
                   double avgDocLength, size_t documentFrequency,
                   size_t totalDocuments) const {
    if (documentFrequency == 0 || totalDocuments == 0) return 0.0;
    
    auto idfVal = idf(documentFrequency, totalDocuments);
    auto numerator = termFrequency * (k1 + 1.0);
    auto denominator = termFrequency + k1 * (1.0 - b + b * docLength / avgDocLength);
    
    return idfVal * numerator / denominator;
}

std::vector<std::string> BM25::tokenize(std::string_view text) const {
    std::vector<std::string> tokens;
    std::string current;
    for (unsigned char c : text) {
        if (std::isalnum(c)) {
            current.push_back(std::tolower(c));
        } else {
            if (!current.empty()) {
                tokens.push_back(current);
                current.clear();
            }
        }
    }
    if (!current.empty()) tokens.push_back(current);
    return tokens;
}

std::vector<ScoredDoc> BM25::rank(const std::string& query,
                                   const InvertedIndex& index,
                                   const std::unordered_map<std::string, size_t>& docLengths) const {
    if (docLengths.empty()) return {};
    
    auto totalDocs = index.totalDocuments();
    auto avgDocLength = std::accumulate(docLengths.begin(), docLengths.end(), 0.0,
        [](double sum, const auto& pair) { return sum + static_cast<double>(pair.second); })
        / static_cast<double>(docLengths.size());
    
    auto queryTerms = tokenize(query);
    std::erase_if(queryTerms, [](const std::string& t) { return t.size() <= 1; });
    
    std::unordered_map<std::string, double> docScores;
    
    for (const auto& term : queryTerms) {
        auto postings = index.getPostings(term);
        auto df = index.getDocumentFrequency(term);
        
        for (const auto& posting : postings) {
            auto docLenIt = docLengths.find(posting.docId);
            if (docLenIt == docLengths.end()) continue;
            
            docScores[posting.docId] += score(
                posting.termFrequency, docLenIt->second,
                avgDocLength, df, totalDocs);
        }
    }
    
    std::vector<ScoredDoc> results;
    results.reserve(docScores.size());
    for (const auto& [docId, sc] : docScores) {
        results.push_back({docId, sc});
    }
    
    std::ranges::sort(results, [](const ScoredDoc& a, const ScoredDoc& b) {
        return a.score > b.score;
    });
    
    return results;
}

std::vector<ScoredDoc> BM25::rankWithFieldBoost(
    const std::string& query,
    const InvertedIndex& index,
    const std::unordered_map<std::string, size_t>& docLengths,
    const std::unordered_map<std::string, double>& fieldBoosts) const {
    return rank(query, index, docLengths);
}
