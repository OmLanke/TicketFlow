#include <gtest/gtest.h>
#include "../algorithms/BM25.h"
#include "../algorithms/InvertedIndex.h"
#include <cmath>

TEST(BM25Test, ScoreComputation) {
    BM25 bm25;
    double score = bm25.score(2, 100, 80.0, 5, 1000);
    EXPECT_GT(score, 0.0);
    EXPECT_LT(score, 10.0);
}

TEST(BM25Test, HigherTFHigherScore) {
    BM25 bm25;
    double score1 = bm25.score(1, 100, 80.0, 5, 1000);
    double score2 = bm25.score(5, 100, 80.0, 5, 1000);
    EXPECT_GT(score2, score1);
}

TEST(BM25Test, RareTermsScoreHigher) {
    BM25 bm25;
    double score1 = bm25.score(1, 100, 80.0, 5, 1000);
    double score2 = bm25.score(1, 100, 80.0, 100, 1000);
    EXPECT_GT(score1, score2);
}

TEST(BM25Test, IDFZeroForAllDocs) {
    BM25 bm25;
    double score = bm25.score(1, 100, 80.0, 1000, 1000);
    EXPECT_GE(score, 0.0);
}

TEST(BM25Test, IDFZeroForZeroDF) {
    BM25 bm25;
    double score = bm25.score(1, 100, 80.0, 0, 1000);
    EXPECT_DOUBLE_EQ(score, 0.0);
}

TEST(BM25Test, EmptyIndexReturnsEmpty) {
    BM25 bm25;
    InvertedIndex index;
    std::unordered_map<std::string, size_t> docLengths;
    auto results = bm25.rank("test query", index, docLengths);
    EXPECT_TRUE(results.empty());
}

TEST(BM25Test, Tokenization) {
    InvertedIndex index;
    index.addDocument("1", "Hello World Test", "", {});
    
    BM25 bm25;
    std::unordered_map<std::string, size_t> docLengths;
    docLengths["1"] = 3;
    
    auto results = bm25.rank("world", index, docLengths);
    EXPECT_EQ(results.size(), 1);
    EXPECT_EQ(results[0].docId, "1");
}
