#include <gtest/gtest.h>
#include "../algorithms/InvertedIndex.h"

class InvertedIndexTest : public ::testing::Test {
protected:
    InvertedIndex index;
    void SetUp() override {
        index.addDocument("1", "Hello World", "A test document", {"tag1"});
        index.addDocument("2", "Hello Universe", "Another document", {"tag2"});
    }
};

TEST_F(InvertedIndexTest, AddDocuments) {
    EXPECT_EQ(index.totalDocuments(), 2);
}

TEST_F(InvertedIndexTest, GetPostings) {
    auto postings = index.getPostings("hello");
    EXPECT_EQ(postings.size(), 2);
}

TEST_F(InvertedIndexTest, GetDocumentFrequency) {
    auto df = index.getDocumentFrequency("hello");
    EXPECT_EQ(df, 2);
    
    df = index.getDocumentFrequency("world");
    EXPECT_EQ(df, 1);
}

TEST_F(InvertedIndexTest, RemoveDocument) {
    index.removeDocument("1");
    EXPECT_EQ(index.totalDocuments(), 1);
    
    auto postings = index.getPostings("hello");
    EXPECT_EQ(postings.size(), 1);
}

TEST_F(InvertedIndexTest, Tokenization) {
    auto tokens = index.tokenize("Hello-World Test!");
    EXPECT_EQ(tokens.size(), 3);
    EXPECT_EQ(tokens[0], "hello");
    EXPECT_EQ(tokens[1], "world");
    EXPECT_EQ(tokens[2], "test");
}

TEST_F(InvertedIndexTest, NonExistentTerm) {
    auto postings = index.getPostings("nonexistent");
    EXPECT_TRUE(postings.empty());
}

TEST_F(InvertedIndexTest, Clear) {
    index.clear();
    EXPECT_EQ(index.totalDocuments(), 0);
}

TEST_F(InvertedIndexTest, ContainsDoc) {
    EXPECT_TRUE(index.containsDoc("1"));
    EXPECT_FALSE(index.containsDoc("3"));
}

TEST_F(InvertedIndexTest, AddDuplicateReplaces) {
    index.addDocument("1", "Replaced Title", "Replaced desc", {});
    EXPECT_EQ(index.totalDocuments(), 2);
    
    auto postings = index.getPostings("replaced");
    EXPECT_EQ(postings.size(), 1);
}
