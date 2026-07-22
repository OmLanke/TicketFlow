#include <gtest/gtest.h>
#include "../algorithms/SimilarityCalculator.h"

TEST(SimilarityCalculatorTest, CosineSimilarityIdentical) {
    std::vector<double> a = {1.0, 2.0, 3.0};
    std::vector<double> b = {1.0, 2.0, 3.0};
    EXPECT_DOUBLE_EQ(SimilarityCalculator::cosineSimilarity(a, b), 1.0);
}

TEST(SimilarityCalculatorTest, CosineSimilarityOrthogonal) {
    std::vector<double> a = {1.0, 0.0};
    std::vector<double> b = {0.0, 1.0};
    EXPECT_DOUBLE_EQ(SimilarityCalculator::cosineSimilarity(a, b), 0.0);
}

TEST(SimilarityCalculatorTest, CosineSimilarityEmpty) {
    EXPECT_DOUBLE_EQ(SimilarityCalculator::cosineSimilarity({}, {}), 0.0);
}

TEST(SimilarityCalculatorTest, JaccardIdentical) {
    std::set<std::string> a = {"a", "b", "c"};
    std::set<std::string> b = {"a", "b", "c"};
    EXPECT_DOUBLE_EQ(SimilarityCalculator::jaccardSimilarity(a, b), 1.0);
}

TEST(SimilarityCalculatorTest, JaccardPartial) {
    std::set<std::string> a = {"a", "b", "c"};
    std::set<std::string> b = {"a", "b", "d"};
    EXPECT_NEAR(SimilarityCalculator::jaccardSimilarity(a, b), 0.5, 0.001);
}

TEST(SimilarityCalculatorTest, JaccardDisjoint) {
    std::set<std::string> a = {"a", "b"};
    std::set<std::string> b = {"c", "d"};
    EXPECT_DOUBLE_EQ(SimilarityCalculator::jaccardSimilarity(a, b), 0.0);
}

TEST(SimilarityCalculatorTest, JaccardEmpty) {
    EXPECT_DOUBLE_EQ(SimilarityCalculator::jaccardSimilarity({}, {}), 1.0);
}

TEST(SimilarityCalculatorTest, EuclideanDistance) {
    std::vector<double> a = {0.0, 0.0};
    std::vector<double> b = {3.0, 4.0};
    EXPECT_NEAR(SimilarityCalculator::euclideanDistance(a, b), 5.0, 0.001);
}

TEST(SimilarityCalculatorTest, PearsonCorrelation) {
    std::vector<double> a = {1.0, 2.0, 3.0, 4.0};
    std::vector<double> b = {2.0, 4.0, 6.0, 8.0};
    EXPECT_NEAR(SimilarityCalculator::pearsonCorrelation(a, b), 1.0, 0.001);
}

TEST(SimilarityCalculatorTest, Softmax) {
    std::vector<double> scores = {1.0, 2.0, 3.0};
    auto result = SimilarityCalculator::softmax(scores);
    EXPECT_EQ(result.size(), 3);
    double sum = std::accumulate(result.begin(), result.end(), 0.0);
    EXPECT_NEAR(sum, 1.0, 0.001);
    EXPECT_GT(result[2], result[1]);
    EXPECT_GT(result[1], result[0]);
}

TEST(SimilarityCalculatorTest, Normalize) {
    std::vector<int> values = {10, 20, 30, 40};
    auto result = SimilarityCalculator::normalize(values);
    EXPECT_DOUBLE_EQ(result[0], 0.0);
    EXPECT_DOUBLE_EQ(result[3], 1.0);
    EXPECT_NEAR(result[1], 1.0/3.0, 0.001);
}
