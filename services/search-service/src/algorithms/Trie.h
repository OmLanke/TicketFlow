#pragma once
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include <memory>
#include <shared_mutex>

class Trie {
public:
    Trie();
    ~Trie() = default;

    void insert(std::string_view word, double frequency = 1.0);
    void remove(std::string_view word);
    std::vector<std::pair<std::string, double>> searchPrefix(std::string_view prefix, size_t limit = 10) const;
    bool contains(std::string_view word) const;
    void clear();

    size_t size() const noexcept { return wordCount_; }

private:
    struct Node {
        std::unordered_map<char, std::unique_ptr<Node>> children;
        bool isEnd{false};
        double frequency{0.0};
    };

    std::unique_ptr<Node> root_;
    mutable std::shared_mutex mutex_;
    size_t wordCount_{0};

    void dfsCollect(const Node* node, std::string& current, 
                    std::vector<std::pair<std::string, double>>& results) const;
    Node* traverse(std::string_view prefix) const;
    std::string toLower(std::string_view s) const;
};
