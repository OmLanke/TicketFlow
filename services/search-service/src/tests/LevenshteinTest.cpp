#include <gtest/gtest.h>
#include "../algorithms/Levenshtein.h"

TEST(LevenshteinTest, ExactMatch) {
    EXPECT_EQ(Levenshtein::distance("hello", "hello"), 0);
}

TEST(LevenshteinTest, OneInsertion) {
    EXPECT_EQ(Levenshtein::distance("hello", "helloo"), 1);
}

TEST(LevenshteinTest, OneDeletion) {
    EXPECT_EQ(Levenshtein::distance("hello", "hell"), 1);
}

TEST(LevenshteinTest, OneSubstitution) {
    EXPECT_EQ(Levenshtein::distance("hello", "hallo"), 1);
}

TEST(LevenshteinTest, CompletelyDifferent) {
    EXPECT_EQ(Levenshtein::distance("abc", "xyz"), 3);
}

TEST(LevenshteinTest, EmptyStrings) {
    EXPECT_EQ(Levenshtein::distance("", ""), 0);
    EXPECT_EQ(Levenshtein::distance("a", ""), 1);
    EXPECT_EQ(Levenshtein::distance("", "a"), 1);
}

TEST(LevenshteinTest, MaxDistEarlyTermination) {
    EXPECT_GT(Levenshtein::distance("abcdef", "xyz", 2), 2);
}

TEST(LevenshteinTest, GetCorrections) {
    std::vector<std::string> dict = {"hello", "help", "world", "hell", "held"};
    auto corrections = Levenshtein::getCorrections("helo", dict, 3, 2);
    
    EXPECT_FALSE(corrections.empty());
    EXPECT_LE(corrections.size(), 3);
    EXPECT_LE(corrections[0].second, 2);
}

TEST(LevenshteinTest, NormalizedSimilarity) {
    EXPECT_DOUBLE_EQ(Levenshtein::normalizedSimilarity("hello", "hello"), 1.0);
    EXPECT_DOUBLE_EQ(Levenshtein::normalizedSimilarity("abc", "xyz"), 0.0);
    EXPECT_GT(Levenshtein::normalizedSimilarity("hello", "hallo"), 0.0);
}
