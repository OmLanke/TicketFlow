#include <gtest/gtest.h>
#include "../algorithms/Trie.h"

TEST(TrieTest, InsertAndContains) {
    Trie trie;
    trie.insert("hello");
    EXPECT_TRUE(trie.contains("hello"));
    EXPECT_FALSE(trie.contains("world"));
    EXPECT_EQ(trie.size(), 1);
}

TEST(TrieTest, InsertMultiple) {
    Trie trie;
    trie.insert("hello");
    trie.insert("help");
    trie.insert("world");
    EXPECT_EQ(trie.size(), 3);
    EXPECT_TRUE(trie.contains("hello"));
    EXPECT_TRUE(trie.contains("help"));
    EXPECT_TRUE(trie.contains("world"));
}

TEST(TrieTest, SearchPrefix) {
    Trie trie;
    trie.insert("hello", 1.0);
    trie.insert("help", 2.0);
    trie.insert("hell", 3.0);
    trie.insert("world", 1.0);
    trie.insert("helicopter", 1.0);

    auto results = trie.searchPrefix("hel");
    EXPECT_GE(results.size(), 3);
    EXPECT_EQ(results[0].first, "hell");
}

TEST(TrieTest, Remove) {
    Trie trie;
    trie.insert("hello");
    trie.insert("help");
    EXPECT_TRUE(trie.contains("hello"));
    trie.remove("hello");
    EXPECT_FALSE(trie.contains("hello"));
    EXPECT_TRUE(trie.contains("help"));
}

TEST(TrieTest, CaseInsensitive) {
    Trie trie;
    trie.insert("Hello");
    EXPECT_TRUE(trie.contains("hello"));
    EXPECT_TRUE(trie.contains("Hello"));
    EXPECT_TRUE(trie.contains("HELLO"));
}

TEST(TrieTest, Clear) {
    Trie trie;
    trie.insert("hello");
    trie.insert("world");
    EXPECT_EQ(trie.size(), 2);
    trie.clear();
    EXPECT_EQ(trie.size(), 0);
    EXPECT_FALSE(trie.contains("hello"));
}

TEST(TrieTest, EmptyPrefix) {
    Trie trie;
    trie.insert("hello");
    trie.insert("world");
    auto results = trie.searchPrefix("");
    EXPECT_EQ(results.size(), 2);
}

TEST(TrieTest, NoMatch) {
    Trie trie;
    trie.insert("hello");
    auto results = trie.searchPrefix("z");
    EXPECT_TRUE(results.empty());
}
