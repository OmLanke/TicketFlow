#include "SearchIndex.h"
#include "../utils/Logger.h"
#include <algorithm>
#include <ranges>

SearchIndex::SearchIndex() = default;

void SearchIndex::indexEvent(const Event& event) {
    std::unique_lock lock(mutex_);
    
    eventStore_[event.id] = event;
    
    if (event.status != "active" && event.status != "published") {
        return;
    }
    
    invertedIndex_.addDocument(event.id, event.title, event.description, event.tags);
    
    auto titleTokens = invertedIndex_.tokenize(event.title);
    for (const auto& token : titleTokens) {
        if (token.size() > 1) {
            trie_.insert(token, event.popularityScore * TITLE_BOOST);
        }
    }
    
    for (const auto& tag : event.tags) {
        auto tagLower = std::string(tag);
        std::ranges::transform(tagLower, tagLower.begin(), [](unsigned char c) {
            return std::tolower(c);
        });
        trie_.insert(tagLower, event.popularityScore * TAG_BOOST);
    }
    
    auto cityLower = std::string(event.city);
    std::ranges::transform(cityLower, cityLower.begin(), [](unsigned char c) {
        return std::tolower(c);
    });
    if (!cityLower.empty()) {
        trie_.insert(cityLower, event.popularityScore);
    }
    
    docLengths_[event.id] = invertedIndex_.tokenize(
        event.title + " " + event.description).size();
    
    Logger::info("Indexed event", {{"eventId", event.id}, {"title", event.title}});
}

void SearchIndex::removeEvent(const std::string& eventId) {
    std::unique_lock lock(mutex_);
    
    invertedIndex_.removeDocument(eventId);
    eventStore_.erase(eventId);
    docLengths_.erase(eventId);
    
    Logger::info("Removed event from index", {{"eventId", eventId}});
}

bool SearchIndex::contains(const std::string& eventId) const {
    std::shared_lock lock(mutex_);
    return eventStore_.contains(eventId);
}

std::unordered_map<std::string, size_t> SearchIndex::getDocLengths() const {
    std::shared_lock lock(mutex_);
    return docLengths_;
}

size_t SearchIndex::size() const noexcept {
    std::shared_lock lock(mutex_);
    return eventStore_.size();
}

std::optional<Event> SearchIndex::getEvent(const std::string& eventId) const {
    std::shared_lock lock(mutex_);
    auto it = eventStore_.find(eventId);
    return it != eventStore_.end() ? std::make_optional(it->second) : std::nullopt;
}

std::vector<Event> SearchIndex::getAllEvents() const {
    std::shared_lock lock(mutex_);
    std::vector<Event> events;
    events.reserve(eventStore_.size());
    for (const auto& [_, event] : eventStore_) {
        events.push_back(event);
    }
    return events;
}

void SearchIndex::rebuildFromEvents(const std::vector<Event>& events) {
    std::unique_lock lock(mutex_);
    
    invertedIndex_.clear();
    trie_.clear();
    eventStore_.clear();
    docLengths_.clear();
    
    for (const auto& event : events) {
        eventStore_[event.id] = event;
        
        if (event.status != "active" && event.status != "published") {
            continue;
        }
        
        invertedIndex_.addDocument(event.id, event.title, event.description, event.tags);
        
        auto titleTokens = invertedIndex_.tokenize(event.title);
        for (const auto& token : titleTokens) {
            if (token.size() > 1) {
                trie_.insert(token, event.popularityScore * TITLE_BOOST);
            }
        }
        
        for (const auto& tag : event.tags) {
            auto tagLower = std::string(tag);
            std::ranges::transform(tagLower, tagLower.begin(), [](unsigned char c) {
                return std::tolower(c);
            });
            trie_.insert(tagLower, event.popularityScore * TAG_BOOST);
        }
        
        docLengths_[event.id] = invertedIndex_.tokenize(
            event.title + " " + event.description).size();
    }
    
    Logger::info("Search index rebuilt", {{"count", eventStore_.size()}});
}
