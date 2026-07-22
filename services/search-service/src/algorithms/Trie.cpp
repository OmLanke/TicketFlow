#include "Trie.h"
#include <algorithm>
#include <cctype>
#include <ranges>

Trie::Trie() : root_(std::make_unique<Node>()) {}

std::string Trie::toLower(std::string_view s) const {
    std::string result;
    result.reserve(s.size());
    std::ranges::transform(s, std::back_inserter(result), [](unsigned char c) {
        return std::tolower(c);
    });
    return result;
}

void Trie::insert(std::string_view word, double frequency) {
    std::unique_lock lock(mutex_);
    auto* node = root_.get();
    auto lower = toLower(word);

    for (char c : lower) {
        if (!node->children.contains(c)) {
            node->children[c] = std::make_unique<Node>();
        }
        node = node->children[c].get();
    }

    if (!node->isEnd) {
        node->isEnd = true;
        ++wordCount_;
    }
    node->frequency = std::max(node->frequency, frequency);
}

void Trie::remove(std::string_view word) {
    std::unique_lock lock(mutex_);
    auto lower = toLower(word);
    
    struct Path { Node* node; char c; };
    std::vector<Path> path;
    auto* node = root_.get();

    for (char c : lower) {
        if (!node->children.contains(c)) return;
        path.push_back({node, c});
        node = node->children[c].get();
    }

    if (!node->isEnd) return;
    node->isEnd = false;
    node->frequency = 0.0;
    --wordCount_;

    for (auto it = path.rbegin(); it != path.rend(); ++it) {
        auto* child = it->node->children[it->c].get();
        if (child->children.empty() && !child->isEnd) {
            it->node->children.erase(it->c);
        } else {
            break;
        }
    }
}

Trie::Node* Trie::traverse(std::string_view prefix) const {
    auto* node = root_.get();
    auto lower = toLower(prefix);
    for (char c : lower) {
        if (!node->children.contains(c)) return nullptr;
        node = node->children[c].get();
    }
    return node;
}

void Trie::dfsCollect(const Node* node, std::string& current,
                      std::vector<std::pair<std::string, double>>& results) const {
    if (node->isEnd) {
        results.emplace_back(current, node->frequency);
    }
    for (const auto& [c, child] : node->children) {
        current.push_back(c);
        dfsCollect(child.get(), current, results);
        current.pop_back();
    }
}

std::vector<std::pair<std::string, double>> Trie::searchPrefix(
    std::string_view prefix, size_t limit) const {
    std::shared_lock lock(mutex_);
    std::vector<std::pair<std::string, double>> results;
    
    auto* node = traverse(prefix);
    if (!node) return results;

    auto lower = toLower(prefix);
    std::string current(lower);
    dfsCollect(node, current, results);

    std::ranges::sort(results, [](const auto& a, const auto& b) {
        return a.second > b.second;
    });

    if (results.size() > limit) results.resize(limit);
    return results;
}

bool Trie::contains(std::string_view word) const {
    std::shared_lock lock(mutex_);
    auto* node = traverse(word);
    return node && node->isEnd;
}

void Trie::clear() {
    std::unique_lock lock(mutex_);
    root_ = std::make_unique<Node>();
    wordCount_ = 0;
}
