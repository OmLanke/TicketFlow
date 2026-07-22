#pragma once
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <shared_mutex>

struct Posting {
    std::string docId;
    size_t termFrequency{0};
    std::vector<size_t> positions;
};

class InvertedIndex {
public:
    InvertedIndex() = default;

    void addDocument(std::string_view docId, std::string_view title,
                     std::string_view description, const std::vector<std::string>& tags);
    void removeDocument(std::string_view docId);
    std::vector<Posting> getPostings(std::string_view term) const;
    size_t getDocumentFrequency(std::string_view term) const;
    size_t totalDocuments() const noexcept;
    size_t termCount() const noexcept;
    std::unordered_set<std::string> getTermsForDoc(std::string_view docId) const;
    std::vector<std::string> tokenize(std::string_view text) const;
    void clear();

    bool containsDoc(std::string_view docId) const;

private:
    void removeDocumentInternal(std::string_view docId);

    std::unordered_map<std::string, std::vector<Posting>> index_;
    std::unordered_map<std::string, std::unordered_set<std::string>> docTerms_;
    std::unordered_map<std::string, size_t> docLengths_;
    std::unordered_set<std::string> stopWords_;
    mutable std::shared_mutex mutex_;
    size_t totalDocs_{0};

    std::vector<std::string> filterStopWords(std::vector<std::string>&& tokens) const;
    void initStopWords();
};
