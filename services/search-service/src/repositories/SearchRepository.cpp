#include "SearchRepository.h"
#include "../utils/Logger.h"
#include "../utils/Metrics.h"
#include <drogon/orm/Exception.h>
#include <chrono>
#include <sstream>

static std::string arrayToString(const std::vector<std::string>& arr) {
    if (arr.empty()) return "{}";
    std::string result = "{";
    for (size_t i = 0; i < arr.size(); ++i) {
        if (i > 0) result += ",";
        result += "\"" + arr[i] + "\"";
    }
    result += "}";
    return result;
}

SearchRepository::SearchRepository(const std::string& connectionString) {
    dbClient_ = drogon::orm::DbClient::newPgClient(connectionString, 10);
    createTables();
}

void SearchRepository::createTables() {
    try {
        auto f = dbClient_->execSqlSync(R"(
            CREATE TABLE IF NOT EXISTS events (
                id TEXT PRIMARY KEY,
                title TEXT NOT NULL,
                description TEXT,
                category TEXT,
                tags TEXT[],
                venue TEXT,
                city TEXT,
                date TEXT,
                popularity_score DOUBLE PRECISION DEFAULT 0.0,
                status TEXT DEFAULT 'active',
                image_url TEXT,
                updated_at TIMESTAMP WITH TIME ZONE DEFAULT NOW()
            )
        )");
        dbClient_->execSqlSync(R"(
            CREATE TABLE IF NOT EXISTS trending_queries (
                id SERIAL PRIMARY KEY,
                query TEXT NOT NULL,
                user_id TEXT,
                searched_at TIMESTAMP WITH TIME ZONE DEFAULT NOW()
            )
        )");
        Logger::info("Database tables initialized");
    } catch (const std::exception& e) {
        Logger::error("Failed to initialize database tables", {{"error", e.what()}});
    }
}

void SearchRepository::saveEvent(const Event& event) {
    try {
        auto tagsStr = arrayToString(event.tags);
        dbClient_->execSqlSync(
            "INSERT INTO events (id, title, description, category, tags, venue, city, date, "
            "popularity_score, status, image_url) VALUES ($1, $2, $3, $4, $5::text[], $6, $7, $8, $9, $10, $11) "
            "ON CONFLICT (id) DO UPDATE SET "
            "title = EXCLUDED.title, description = EXCLUDED.description, "
            "category = EXCLUDED.category, tags = EXCLUDED.tags, "
            "venue = EXCLUDED.venue, city = EXCLUDED.city, date = EXCLUDED.date, "
            "popularity_score = EXCLUDED.popularity_score, status = EXCLUDED.status, "
            "image_url = EXCLUDED.image_url, updated_at = NOW()",
            event.id, event.title, event.description, event.category,
            tagsStr, event.venue, event.city, event.date,
            event.popularityScore, event.status, event.imageUrl);
    } catch (const std::exception& e) {
        Logger::error("Failed to save event", {{"eventId", event.id}, {"error", e.what()}});
    }
}

void SearchRepository::updateEvent(const Event& event) { saveEvent(event); }

void SearchRepository::deleteEvent(const std::string& eventId) {
    try {
        dbClient_->execSqlSync("DELETE FROM events WHERE id = $1", eventId);
    } catch (const std::exception& e) {
        Logger::error("Failed to delete event", {{"eventId", eventId}, {"error", e.what()}});
    }
}

std::optional<Event> SearchRepository::getEvent(const std::string& eventId) {
    try {
        auto result = dbClient_->execSqlSync(
            "SELECT * FROM events WHERE id = $1", eventId);
        if (result.empty()) return std::nullopt;
        auto row = result[0];
        Event event;
        event.id = row["id"].as<std::string>();
        event.title = row["title"].as<std::string>();
        event.description = row["description"].as<std::string>();
        event.category = row["category"].as<std::string>();
        event.venue = row["venue"].as<std::string>();
        event.city = row["city"].as<std::string>();
        event.date = row["date"].as<std::string>();
        event.popularityScore = row["popularity_score"].as<double>();
        event.status = row["status"].as<std::string>();
        event.imageUrl = row["image_url"].as<std::string>();
        return event;
    } catch (const std::exception& e) {
        Logger::error("Failed to get event", {{"eventId", eventId}, {"error", e.what()}});
        return std::nullopt;
    }
}

std::vector<Event> SearchRepository::getAllEvents() {
    std::vector<Event> events;
    try {
        auto result = dbClient_->execSqlSync(
            "SELECT * FROM events WHERE status != 'deleted'");
        for (const auto& row : result) {
            Event event;
            event.id = row["id"].as<std::string>();
            event.title = row["title"].as<std::string>();
            event.description = row["description"].as<std::string>();
            event.category = row["category"].as<std::string>();
            event.venue = row["venue"].as<std::string>();
            event.city = row["city"].as<std::string>();
            event.date = row["date"].as<std::string>();
            event.popularityScore = row["popularity_score"].as<double>();
            event.status = row["status"].as<std::string>();
            event.imageUrl = row["image_url"].as<std::string>();
            events.push_back(event);
        }
    } catch (const std::exception& e) {
        Logger::error("Failed to get all events", {{"error", e.what()}});
    }
    return events;
}

void SearchRepository::saveTrendingQuery(const std::string& query, const std::string& userId) {
    try {
        dbClient_->execSqlSync(
            "INSERT INTO trending_queries (query, user_id) VALUES ($1, $2)",
            query, userId);
    } catch (const std::exception& e) {
        Logger::warn("Failed to save trending query", {{"query", query}});
    }
}

std::vector<std::string> SearchRepository::getTrendingQueries(size_t limit) {
    std::vector<std::string> queries;
    try {
        auto result = dbClient_->execSqlSync(R"(
            SELECT query, COUNT(*) as cnt 
            FROM trending_queries 
            WHERE searched_at > NOW() - INTERVAL '24 hours'
            GROUP BY query 
            ORDER BY cnt DESC 
            LIMIT $1
        )", static_cast<int>(limit));
        for (const auto& row : result) {
            queries.push_back(row["query"].as<std::string>());
        }
    } catch (const std::exception& e) {
        Logger::warn("Failed to get trending queries", {{"error", e.what()}});
    }
    return queries;
}
