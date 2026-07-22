#pragma once
#include "../models/Event.h"
#include <drogon/orm/DbClient.h>
#include <optional>
#include <string>
#include <vector>
#include <memory>

class SearchRepository {
public:
    explicit SearchRepository(const std::string& connectionString);

    void saveEvent(const Event& event);
    void updateEvent(const Event& event);
    void deleteEvent(const std::string& eventId);
    std::optional<Event> getEvent(const std::string& eventId);
    std::vector<Event> getAllEvents();
    
    void saveTrendingQuery(const std::string& query, const std::string& userId);
    std::vector<std::string> getTrendingQueries(size_t limit = 10);
    
    void saveSearchHistory(const std::string& query, const std::string& userId, size_t resultCount);
    size_t getSearchCount(const std::string& query);

private:
    std::shared_ptr<drogon::orm::DbClient> dbClient_;
    void createTables();
};
