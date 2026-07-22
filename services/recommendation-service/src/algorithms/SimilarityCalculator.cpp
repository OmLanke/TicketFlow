#include "SimilarityCalculator.h"
#include <cmath>
#include <numeric>
#include <algorithm>
#include <iterator>

double SimilarityCalculator::cosineSimilarity(const std::vector<double>& a, const std::vector<double>& b) {
    if (a.size() != b.size() || a.empty()) return 0.0;

    double dot = 0.0, normA = 0.0, normB = 0.0;
    for (size_t i = 0; i < a.size(); ++i) {
        dot += a[i] * b[i];
        normA += a[i] * a[i];
        normB += b[i] * b[i];
    }

    if (normA == 0.0 || normB == 0.0) return 0.0;
    return dot / (std::sqrt(normA) * std::sqrt(normB));
}

double SimilarityCalculator::jaccardSimilarity(const std::set<std::string>& a, const std::set<std::string>& b) {
    if (a.empty() && b.empty()) return 1.0;

    std::set<std::string> intersection;
    std::set_intersection(a.begin(), a.end(), b.begin(), b.end(),
        std::inserter(intersection, intersection.begin()));

    std::set<std::string> union_;
    std::set_union(a.begin(), a.end(), b.begin(), b.end(),
        std::inserter(union_, union_.begin()));

    return union_.empty() ? 0.0 : static_cast<double>(intersection.size()) / union_.size();
}

double SimilarityCalculator::euclideanDistance(const std::vector<double>& a, const std::vector<double>& b) {
    if (a.size() != b.size()) return std::numeric_limits<double>::max();

    double sum = 0.0;
    for (size_t i = 0; i < a.size(); ++i) {
        double diff = a[i] - b[i];
        sum += diff * diff;
    }
    return std::sqrt(sum);
}

double SimilarityCalculator::pearsonCorrelation(const std::vector<double>& a, const std::vector<double>& b) {
    if (a.size() != b.size() || a.size() < 2) return 0.0;

    double meanA = std::accumulate(a.begin(), a.end(), 0.0) / a.size();
    double meanB = std::accumulate(b.begin(), b.end(), 0.0) / b.size();

    double cov = 0.0, varA = 0.0, varB = 0.0;
    for (size_t i = 0; i < a.size(); ++i) {
        double diffA = a[i] - meanA;
        double diffB = b[i] - meanB;
        cov += diffA * diffB;
        varA += diffA * diffA;
        varB += diffB * diffB;
    }

    if (varA == 0.0 || varB == 0.0) return 0.0;
    return cov / (std::sqrt(varA) * std::sqrt(varB));
}

std::vector<double> SimilarityCalculator::softmax(const std::vector<double>& scores) {
    if (scores.empty()) return {};

    double maxScore = *std::max_element(scores.begin(), scores.end());
    std::vector<double> exps;
    exps.reserve(scores.size());
    double sum = 0.0;
    for (double s : scores) {
        double e = std::exp(s - maxScore);
        exps.push_back(e);
        sum += e;
    }

    if (sum == 0.0) return std::vector<double>(scores.size(), 1.0 / scores.size());

    for (auto& e : exps) e /= sum;
    return exps;
}
