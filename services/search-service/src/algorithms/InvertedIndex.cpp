#include "InvertedIndex.h"
#include <algorithm>
#include <cctype>
#include <sstream>
#include <ranges>

void InvertedIndex::initStopWords() {
    stopWords_ = {
        "a", "an", "the", "and", "or", "but", "in", "on", "at", "to", "for",
        "of", "with", "by", "from", "is", "are", "was", "were", "be", "been",
        "being", "have", "has", "had", "do", "does", "did", "will", "would",
        "could", "should", "may", "might", "shall", "can", "it", "its", "this",
        "that", "these", "those", "we", "you", "they", "he", "she", "not",
        "no", "nor", "so", "if", "as", "than", "then", "just", "about", "up",
        "out", "also", "very", "too", "only", "over", "such", "more", "most",
        "some", "any", "each", "every", "both", "few", "into", "during",
        "before", "after", "between", "through", "against", "without",
        "because", "under", "around", "among", "all", "here", "there", "when",
        "where", "why", "how", "what", "which", "who", "whom"
    };
}

std::vector<std::string> InvertedIndex::tokenize(std::string_view text) const {
    std::vector<std::string> tokens;
    std::string current;
    
    for (unsigned char c : text) {
        if (std::isalnum(c)) {
            current.push_back(std::tolower(c));
        } else {
            if (!current.empty()) {
                tokens.push_back(current);
                current.clear();
            }
        }
    }
    if (!current.empty()) tokens.push_back(current);
    
    return tokens;
}

std::vector<std::string> InvertedIndex::filterStopWords(
    std::vector<std::string>&& tokens) const {
    std::erase_if(tokens, [this](const std::string& t) {
        return stopWords_.contains(t) || t.size() <= 1;
    });
    return std::move(tokens);
}

void InvertedIndex::addDocument(std::string_view docId, std::string_view title,
                                 std::string_view description, const std::vector<std::string>& tags) {
    std::unique_lock lock(mutex_);
    
    if (stopWords_.empty()) initStopWords();
    
    if (docTerms_.contains(std::string(docId))) {
        removeDocumentInternal(docId);
    }
    
    std::string fullText(title);
    fullText += " " + std::string(description);
    for (const auto& tag : tags) fullText += " " + tag;
    
    auto tokens = tokenize(fullText);
    tokens = filterStopWords(std::move(tokens));
    
    size_t pos = 0;
    std::unordered_map<std::string, std::vector<size_t>> termPositions;
    for (const auto& token : tokens) {
        termPositions[token].push_back(pos++);
    }
    
    std::unordered_set<std::string> docTermSet;
    for (const auto& [term, positions] : termPositions) {
        Posting posting;
        posting.docId = docId;
        posting.termFrequency = positions.size();
        posting.positions = positions;
        index_[term].push_back(std::move(posting));
        docTermSet.insert(term);
    }
    
    docTerms_[std::string(docId)] = std::move(docTermSet);
    docLengths_[std::string(docId)] = tokens.size();
    ++totalDocs_;
}

void InvertedIndex::removeDocument(std::string_view docId) {
    std::unique_lock lock(mutex_);
    removeDocumentInternal(docId);
}

void InvertedIndex::removeDocumentInternal(std::string_view docId) {
    auto it = docTerms_.find(std::string(docId));
    if (it == docTerms_.end()) return;
    
    for (const auto& term : it->second) {
        auto& postings = index_[term];
        std::erase_if(postings, [&](const Posting& p) {
            return p.docId == docId;
        });
        if (postings.empty()) {
            index_.erase(term);
        }
    }
    
    docTerms_.erase(it);
    docLengths_.erase(std::string(docId));
    --totalDocs_;
}

std::vector<Posting> InvertedIndex::getPostings(std::string_view term) const {
    std::shared_lock lock(mutex_);
    auto it = index_.find(std::string(term));
    if (it == index_.end()) return {};
    return it->second;
}

size_t InvertedIndex::getDocumentFrequency(std::string_view term) const {
    std::shared_lock lock(mutex_);
    auto it = index_.find(std::string(term));
    return it != index_.end() ? it->second.size() : 0;
}

size_t InvertedIndex::totalDocuments() const noexcept {
    std::shared_lock lock(mutex_);
    return totalDocs_;
}

size_t InvertedIndex::termCount() const noexcept {
    std::shared_lock lock(mutex_);
    return index_.size();
}

std::unordered_set<std::string> InvertedIndex::getTermsForDoc(std::string_view docId) const {
    std::shared_lock lock(mutex_);
    auto it = docTerms_.find(std::string(docId));
    return it != docTerms_.end() ? it->second : std::unordered_set<std::string>{};
}

bool InvertedIndex::containsDoc(std::string_view docId) const {
    std::shared_lock lock(mutex_);
    return docTerms_.contains(std::string(docId));
}

void InvertedIndex::clear() {
    std::unique_lock lock(mutex_);
    index_.clear();
    docTerms_.clear();
    docLengths_.clear();
    totalDocs_ = 0;
}
