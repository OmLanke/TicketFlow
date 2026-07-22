#pragma once
#include "SearchIndex.h"
#include "../repositories/SearchRepository.h"
#include "../kafka/KafkaProducer.h"
#include "../models/Event.h"
#include "../models/SearchResult.h"
#include <memory>
#include <string>
#include <vector>

class SearchService {
public:
    SearchService(std::shared_ptr<SearchIndex> index,
                  std::shared_ptr<SearchRepository> repo,
                  std::shared_ptr<KafkaProducer> producer);
    
    SearchResults search(const std::string& query, size_t limit = 20, size_t offset = 0);
    std::vector<std::string> autocomplete(const std::string& prefix, size_t limit = 10);
    std::vector<std::string> trending(size_t limit = 10);
    
    void indexEvent(const Event& event);
    void removeEvent(const std::string& eventId);
    void handleEventCreated(const json& eventData);
    void handleEventUpdated(const json& eventData);
    void handleEventDeleted(const json& eventData);
    
    void rebuildIndex();
    
    size_t indexSize() const noexcept { return index_->size(); }

private:
    std::shared_ptr<SearchIndex> index_;
    std::shared_ptr<SearchRepository> repo_;
    std::shared_ptr<KafkaProducer> producer_;
    
    std::vector<std::string> getCorrections(const std::string& term);
    std::string generateHighlight(const Event& event, const std::vector<std::string>& terms);
};
