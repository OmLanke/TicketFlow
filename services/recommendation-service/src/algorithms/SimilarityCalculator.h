#pragma once
#include <vector>
#include <set>
#include <string>
#include <unordered_map>
#include <cmath>
#include <algorithm>
#include <numeric>

class SimilarityCalculator {
public:
    static double cosineSimilarity(const std::vector<double>& a, const std::vector<double>& b);

    static double jaccardSimilarity(const std::set<std::string>& a, const std::set<std::string>& b);

    static double euclideanDistance(const std::vector<double>& a, const std::vector<double>& b);

    static double pearsonCorrelation(const std::vector<double>& a, const std::vector<double>& b);

    static std::vector<double> softmax(const std::vector<double>& scores);

    template<typename T>
    static std::vector<double> normalize(const std::vector<T>& values) {
        if (values.empty()) return {};
        auto [min, max] = std::minmax_element(values.begin(), values.end());
        double minVal = static_cast<double>(*min);
        double maxVal = static_cast<double>(*max);
        if (maxVal == minVal) return std::vector<double>(values.size(), 0.5);
        
        std::vector<double> result;
        result.reserve(values.size());
        for (const auto& v : values) {
            result.push_back((static_cast<double>(v) - minVal) / (maxVal - minVal));
        }
        return result;
    }
};
