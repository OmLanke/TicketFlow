#pragma once
#include "../algorithms/Trie.h"
#include "../algorithms/InvertedIndex.h"
#include "../algorithms/BM25.h"
#include "../models/Event.h"
#include <shared_mutex>
#include <unordered_map>
#include <string>

class SearchIndex {
public:
    SearchIndex();
    
    void indexEvent(const Event& event);
    void removeEvent(const std::string& eventId);
    bool contains(const std::string& eventId) const;
    
    const Trie& getTrie() const noexcept { return trie_; }
    const InvertedIndex& getInvertedIndex() const noexcept { return invertedIndex_; }
    const BM25& getBM25() const noexcept { return bm25_; }
    
    std::unordered_map<std::string, size_t> getDocLengths() const;
    size_t size() const noexcept;
    std::optional<Event> getEvent(const std::string& eventId) const;
    std::vector<Event> getAllEvents() const;
    
    void rebuildFromEvents(const std::vector<Event>& events);

private:
    Trie trie_;
    InvertedIndex invertedIndex_;
    BM25 bm25_;
    std::unordered_map<std::string, Event> eventStore_;
    std::unordered_map<std::string, size_t> docLengths_;
    mutable std::shared_mutex mutex_;
    
    static constexpr double TITLE_BOOST = 3.0;
    static constexpr double TAG_BOOST = 2.0;
};
