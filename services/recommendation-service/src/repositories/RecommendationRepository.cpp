#include "RecommendationRepository.h"
#include "../utils/Logger.h"
#include <drogon/orm/Exception.h>
#include <sstream>

static std::string vecToPgArray(const std::vector<std::string>& vec) {
    if (vec.empty()) return "{}";
    std::ostringstream os;
    os << "{";
    for (size_t i = 0; i < vec.size(); ++i) {
        if (i > 0) os << ",";
        os << "\"" << vec[i] << "\"";
    }
    os << "}";
    return os.str();
}

RecommendationRepository::RecommendationRepository(const std::string& connectionString) {
    dbClient_ = drogon::orm::DbClient::newPgClient(connectionString, 10);
    createTables();
}

void RecommendationRepository::createTables() {
    try {
        dbClient_->execSqlSync(R"(
            CREATE TABLE IF NOT EXISTS events (
                id TEXT PRIMARY KEY, title TEXT, description TEXT, category TEXT,
                tags TEXT[], venue TEXT, city TEXT, date TEXT,
                popularity_score DOUBLE PRECISION DEFAULT 0.0,
                status TEXT DEFAULT 'active', image_url TEXT,
                updated_at TIMESTAMP WITH TIME ZONE DEFAULT NOW()
            );
            CREATE TABLE IF NOT EXISTS user_profiles (
                user_id TEXT PRIMARY KEY,
                preferred_category TEXT,
                preferred_tags TEXT[],
                booked_event_ids TEXT[],
                searched_queries TEXT[],
                last_active TIMESTAMP WITH TIME ZONE DEFAULT NOW()
            );
            CREATE TABLE IF NOT EXISTS interactions (
                id SERIAL PRIMARY KEY,
                user_id TEXT NOT NULL,
                event_id TEXT NOT NULL,
                interaction_type TEXT NOT NULL,
                weight DOUBLE PRECISION DEFAULT 1.0,
                timestamp TIMESTAMP WITH TIME ZONE DEFAULT NOW()
            );
            CREATE TABLE IF NOT EXISTS recommendation_cache (
                user_id TEXT PRIMARY KEY,
                data JSONB,
                expires_at TIMESTAMP WITH TIME ZONE
            );
            CREATE INDEX IF NOT EXISTS idx_interactions_user ON interactions(user_id);
            CREATE INDEX IF NOT EXISTS idx_interactions_event ON interactions(event_id);
            CREATE INDEX IF NOT EXISTS idx_interactions_type ON interactions(interaction_type);
        )");
        Logger::info("Database tables initialized");
    } catch (const std::exception& e) {
        Logger::error("Failed to initialize DB tables", {{"error", e.what()}});
    }
}

void RecommendationRepository::saveEvent(const Event& event) {
    try {
        dbClient_->execSqlSync(
            "INSERT INTO events (id, title, description, category, tags, venue, city, date, "
            "popularity_score, status, image_url) VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9, $10, $11) "
            "ON CONFLICT (id) DO UPDATE SET title=EXCLUDED.title, description=EXCLUDED.description, "
            "category=EXCLUDED.category, tags=EXCLUDED.tags, venue=EXCLUDED.venue, city=EXCLUDED.city, "
            "date=EXCLUDED.date, popularity_score=EXCLUDED.popularity_score, status=EXCLUDED.status, "
            "image_url=EXCLUDED.image_url, updated_at=NOW()",
            event.id, event.title, event.description, event.category, vecToPgArray(event.tags),
            event.venue, event.city, event.date, event.popularityScore, event.status, event.imageUrl);
    } catch (const std::exception& e) {
        Logger::error("Failed to save event", {{"eventId", event.id}, {"error", e.what()}});
    }
}

void RecommendationRepository::updateEvent(const Event& event) { saveEvent(event); }

std::optional<Event> RecommendationRepository::getEvent(const std::string& eventId) {
    try {
        auto result = dbClient_->execSqlSync("SELECT * FROM events WHERE id = $1", eventId);
        if (result.empty()) return std::nullopt;
        Event event;
        event.id = result[0]["id"].as<std::string>();
        event.title = result[0]["title"].as<std::string>();
        event.description = result[0]["description"].as<std::string>();
        event.category = result[0]["category"].as<std::string>();
        event.venue = result[0]["venue"].as<std::string>();
        event.city = result[0]["city"].as<std::string>();
        event.date = result[0]["date"].as<std::string>();
        event.popularityScore = result[0]["popularity_score"].as<double>();
        event.status = result[0]["status"].as<std::string>();
        event.imageUrl = result[0]["image_url"].as<std::string>();
        return event;
    } catch (const std::exception& e) { return std::nullopt; }
}

std::vector<Event> RecommendationRepository::getAllEvents() {
    std::vector<Event> events;
    try {
        auto result = dbClient_->execSqlSync(
            "SELECT * FROM events WHERE status != 'deleted' ORDER BY popularity_score DESC");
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
    } catch (const std::exception& e) { Logger::warn("Failed to get all events", {{"error", e.what()}}); }
    return events;
}

void RecommendationRepository::saveUserProfile(const UserProfile& profile) {
    try {
        dbClient_->execSqlSync(
            "INSERT INTO user_profiles (user_id, preferred_category, preferred_tags, booked_event_ids, "
            "searched_queries, last_active) VALUES ($1, $2, $3, $4, $5, NOW()) "
            "ON CONFLICT (user_id) DO UPDATE SET "
            "preferred_category=EXCLUDED.preferred_category, preferred_tags=EXCLUDED.preferred_tags, "
            "booked_event_ids=EXCLUDED.booked_event_ids, searched_queries=EXCLUDED.searched_queries, "
            "last_active=NOW()",
            profile.userId, profile.preferredCategory,
            vecToPgArray(profile.preferredTags), vecToPgArray(profile.bookedEventIds),
            vecToPgArray(profile.searchedQueries));
    } catch (const std::exception& e) { Logger::warn("Failed to save user profile", {{"userId", profile.userId}}); }
}

std::optional<UserProfile> RecommendationRepository::getUserProfile(const std::string& userId) {
    try {
        auto result = dbClient_->execSqlSync("SELECT * FROM user_profiles WHERE user_id = $1", userId);
        if (result.empty()) return std::nullopt;
        UserProfile profile;
        profile.userId = result[0]["user_id"].as<std::string>();
        profile.preferredCategory = result[0]["preferred_category"].as<std::string>();
        profile.lastActive = std::chrono::system_clock::now();
        return profile;
    } catch (const std::exception& e) { return std::nullopt; }
}

void RecommendationRepository::saveInteraction(const Interaction& interaction) {
    try {
        dbClient_->execSqlSync(
            "INSERT INTO interactions (user_id, event_id, interaction_type, weight) VALUES ($1, $2, $3, $4)",
            interaction.userId, interaction.eventId, interaction.interactionType, interaction.weight);
    } catch (const std::exception& e) { Logger::warn("Failed to save interaction", {{"error", e.what()}}); }
}

std::vector<Interaction> RecommendationRepository::getAllInteractions(int limit) {
    std::vector<Interaction> interactions;
    try {
        auto result = dbClient_->execSqlSync(
            "SELECT * FROM interactions ORDER BY timestamp DESC LIMIT $1", limit);
        for (const auto& row : result) {
            Interaction interaction;
            interaction.userId = row["user_id"].as<std::string>();
            interaction.eventId = row["event_id"].as<std::string>();
            interaction.interactionType = row["interaction_type"].as<std::string>();
            interaction.weight = row["weight"].as<double>();
            interactions.push_back(interaction);
        }
    } catch (const std::exception& e) { Logger::warn("Failed to get interactions", {{"error", e.what()}}); }
    return interactions;
}

std::vector<Interaction> RecommendationRepository::getRecentInteractions() {
    std::vector<Interaction> interactions;
    try {
        auto result = dbClient_->execSqlSync(
            "SELECT * FROM interactions WHERE timestamp > NOW() - INTERVAL '24 hours'");
        for (const auto& row : result) {
            Interaction interaction;
            interaction.userId = row["user_id"].as<std::string>();
            interaction.eventId = row["event_id"].as<std::string>();
            interaction.interactionType = row["interaction_type"].as<std::string>();
            interaction.weight = row["weight"].as<double>();
            interactions.push_back(interaction);
        }
    } catch (const std::exception& e) {}
    return interactions;
}

std::vector<Interaction> RecommendationRepository::getInteractionsByUser(const std::string& userId) {
    std::vector<Interaction> interactions;
    try {
        auto result = dbClient_->execSqlSync(
            "SELECT * FROM interactions WHERE user_id = $1 ORDER BY timestamp DESC", userId);
        for (const auto& row : result) {
            interactions.push_back({
                row["user_id"].as<std::string>(), row["event_id"].as<std::string>(),
                row["interaction_type"].as<std::string>(), row["weight"].as<double>(), {}
            });
        }
    } catch (const std::exception& e) {}
    return interactions;
}

std::vector<Interaction> RecommendationRepository::getInteractionsByEvent(const std::string& eventId, int limit) {
    std::vector<Interaction> interactions;
    try {
        auto result = dbClient_->execSqlSync(
            "SELECT * FROM interactions WHERE event_id = $1 ORDER BY timestamp DESC LIMIT $2",
            eventId, limit);
        for (const auto& row : result) {
            interactions.push_back({
                row["user_id"].as<std::string>(), row["event_id"].as<std::string>(),
                row["interaction_type"].as<std::string>(), row["weight"].as<double>(), {}
            });
        }
    } catch (const std::exception& e) {}
    return interactions;
}

void RecommendationRepository::updatePopularityScore(const std::string& eventId, double score) {
    try {
        dbClient_->execSqlSync("UPDATE events SET popularity_score = $1 WHERE id = $2", score, eventId);
    } catch (const std::exception& e) {}
}

void RecommendationRepository::cacheRecommendation(const std::string& userId, const std::string& data, int ttlSeconds) {
    try {
        dbClient_->execSqlSync(
            "INSERT INTO recommendation_cache (user_id, data, expires_at) VALUES ($1, $2::jsonb, NOW() + make_interval(secs => $3)) "
            "ON CONFLICT (user_id) DO UPDATE SET data = EXCLUDED.data, expires_at = EXCLUDED.expires_at",
            userId, data, ttlSeconds);
    } catch (const std::exception& e) { Logger::warn("Failed to cache recommendation", {{"userId", userId}}); }
}

std::optional<std::string> RecommendationRepository::getCachedRecommendation(const std::string& userId) {
    try {
        auto result = dbClient_->execSqlSync(
            "SELECT data FROM recommendation_cache WHERE user_id = $1 AND expires_at > NOW()", userId);
        if (result.empty()) return std::nullopt;
        return result[0]["data"].as<std::string>();
    } catch (const std::exception& e) { return std::nullopt; }
}

void RecommendationRepository::invalidateCache(const std::string& userId) {
    try {
        dbClient_->execSqlSync("DELETE FROM recommendation_cache WHERE user_id = $1", userId);
    } catch (const std::exception& e) {}
}
