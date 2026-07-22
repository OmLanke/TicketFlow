#include <gtest/gtest.h>
#include "../algorithms/Ngram.h"

TEST(NgramTest, GenerateTrigrams) {
    auto ngrams = Ngram::generateNgrams("hello", 3);
    EXPECT_TRUE(ngrams.contains("hel"));
    EXPECT_TRUE(ngrams.contains("ell"));
    EXPECT_TRUE(ngrams.contains("llo"));
    EXPECT_EQ(ngrams.size(), 3);
}

TEST(NgramTest, ShortWord) {
    auto ngrams = Ngram::generateNgrams("hi", 3);
    EXPECT_EQ(ngrams.size(), 1);
    EXPECT_TRUE(ngrams.contains("hi"));
}

TEST(NgramTest, ExactMatchSimilarity) {
    auto sim = Ngram::similarity("hello", "hello");
    EXPECT_DOUBLE_EQ(sim, 1.0);
}

TEST(NgramTest, PartialSimilarity) {
    auto sim = Ngram::similarity("hello", "hallo");
    EXPECT_GT(sim, 0.0);
    EXPECT_LT(sim, 1.0);
}

TEST(NgramTest, NoSimilarity) {
    auto sim = Ngram::similarity("abc", "xyz");
    EXPECT_DOUBLE_EQ(sim, 0.0);
}

TEST(NgramTest, FindSimilar) {
    std::vector<std::string> dict = {"hello", "help", "world", "hallo", "helicopter"};
    auto results = Ngram::findSimilar("hello", dict, 0.3, 3);
    EXPECT_FALSE(results.empty());
    EXPECT_EQ(results[0].first, "hello");
    EXPECT_DOUBLE_EQ(results[0].second, 1.0);
}

TEST(NgramTest, EmptyStrings) {
    auto sim = Ngram::similarity("", "");
    EXPECT_DOUBLE_EQ(sim, 1.0);
}

TEST(NgramTest, DifferentNGramSize) {
    auto ngrams = Ngram::generateNgrams("hello", 2);
    EXPECT_TRUE(ngrams.contains("he"));
    EXPECT_TRUE(ngrams.contains("el"));
}
