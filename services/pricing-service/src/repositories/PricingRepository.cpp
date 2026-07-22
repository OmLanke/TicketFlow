#include "PricingRepository.h"
#include "../utils/Logger.h"
#include "../utils/Metrics.h"
#include <drogon/orm/Exception.h>
#include <chrono>

PricingRepository::PricingRepository(const std::string& connectionString) {
    dbClient_ = drogon::orm::DbClient::newPgClient(connectionString, 10);
    createTables();
}

void PricingRepository::createTables() {
    try {
        dbClient_->execSqlSync(R"(
            CREATE TABLE IF NOT EXISTS pricing_stats (
                event_id TEXT PRIMARY KEY,
                total_bookings INT DEFAULT 0,
                total_capacity INT DEFAULT 0,
                demand_ratio DOUBLE PRECISION DEFAULT 0.0,
                average_price DOUBLE PRECISION DEFAULT 0.0,
                popularity_score DOUBLE PRECISION DEFAULT 0.0,
                event_date TIMESTAMP WITH TIME ZONE,
                updated_at TIMESTAMP WITH TIME ZONE DEFAULT NOW()
            );
            CREATE TABLE IF NOT EXISTS pricing_rules (
                id TEXT PRIMARY KEY,
                name TEXT NOT NULL,
                rule_type TEXT NOT NULL,
                description TEXT,
                configuration JSONB DEFAULT '{}',
                active BOOLEAN DEFAULT true,
                created_at TIMESTAMP WITH TIME ZONE DEFAULT NOW()
            );
            CREATE TABLE IF NOT EXISTS coupon_usage (
                id SERIAL PRIMARY KEY,
                coupon_code TEXT NOT NULL,
                user_id TEXT,
                used_at TIMESTAMP WITH TIME ZONE DEFAULT NOW()
            );
            CREATE INDEX IF NOT EXISTS idx_coupon_usage_code ON coupon_usage(coupon_code);
        )");
        Logger::info("Database tables initialized");
    } catch (const std::exception& e) {
        Logger::error("Failed to initialize DB tables", {{"error", e.what()}});
    }
}

void PricingRepository::savePricingStats(const PricingStatistics& stats) {
    try {
        dbClient_->execSqlSync(
            "INSERT INTO pricing_stats (event_id, total_bookings, total_capacity, demand_ratio, "
            "average_price, popularity_score, event_date) "
            "VALUES ($1, $2, $3, $4, $5, $6, $7) "
            "ON CONFLICT (event_id) DO UPDATE SET "
            "total_bookings = EXCLUDED.total_bookings, total_capacity = EXCLUDED.total_capacity, "
            "demand_ratio = EXCLUDED.demand_ratio, average_price = EXCLUDED.average_price, "
            "popularity_score = EXCLUDED.popularity_score, event_date = EXCLUDED.event_date, "
            "updated_at = NOW()",
            stats.eventId, stats.totalBookings, stats.totalCapacity, stats.demandRatio,
            stats.averagePrice, stats.popularityScore,
            std::chrono::duration_cast<std::chrono::microseconds>(
                stats.eventDate.time_since_epoch()).count());
    } catch (const std::exception& e) {
        Logger::error("Failed to save pricing stats", {{"eventId", stats.eventId}, {"error", e.what()}});
    }
}

std::optional<PricingStatistics> PricingRepository::getPricingStats(const std::string& eventId) {
    try {
        auto result = dbClient_->execSqlSync(
            "SELECT * FROM pricing_stats WHERE event_id = $1", eventId);
        if (result.empty()) return std::nullopt;

        PricingStatistics stats;
        stats.eventId = result[0]["event_id"].as<std::string>();
        stats.totalBookings = result[0]["total_bookings"].as<int>();
        stats.totalCapacity = result[0]["total_capacity"].as<int>();
        stats.demandRatio = result[0]["demand_ratio"].as<double>();
        stats.averagePrice = result[0]["average_price"].as<double>();
        stats.popularityScore = result[0]["popularity_score"].as<double>();
        auto ts = result[0]["event_date"].as<long long>();
        stats.eventDate = std::chrono::system_clock::time_point(
            std::chrono::microseconds(ts));
        return stats;
    } catch (const std::exception& e) {
        Logger::error("Failed to get pricing stats", {{"eventId", eventId}, {"error", e.what()}});
        return std::nullopt;
    }
}

void PricingRepository::updatePricingStats(const std::string& eventId, int bookingsDelta, double price) {
    try {
        dbClient_->execSqlSync(R"(
            UPDATE pricing_stats SET
                total_bookings = total_bookings + $1,
                average_price = CASE WHEN total_bookings > 0
                    THEN (average_price * (total_bookings - $1) + $2 * $3) / total_bookings
                    ELSE $2 END,
                demand_ratio = LEAST(1.0, total_bookings::DOUBLE PRECISION / NULLIF(total_capacity, 0)),
                updated_at = NOW()
            WHERE event_id = $4
        )", bookingsDelta, price, std::abs(bookingsDelta), eventId);
    } catch (const std::exception& e) {
        Logger::warn("Failed to update pricing stats", {{"eventId", eventId}, {"error", e.what()}});
    }
}

std::vector<PricingRule> PricingRepository::getPricingRules() {
    std::vector<PricingRule> rules;
    try {
        auto result = dbClient_->execSqlSync("SELECT * FROM pricing_rules ORDER BY created_at DESC");
        for (const auto& row : result) {
            PricingRule rule;
            rule.id = row["id"].as<std::string>();
            rule.name = row["name"].as<std::string>();
            rule.ruleType = row["rule_type"].as<std::string>();
            rule.description = row["description"].as<std::string>();
            rule.configuration = nlohmann::json::parse(row["configuration"].as<std::string>());
            rule.active = row["active"].as<bool>();
            rules.push_back(rule);
        }
    } catch (const std::exception& e) {
        Logger::warn("Failed to get pricing rules", {{"error", e.what()}});
    }
    return rules;
}

std::vector<PricingRule> PricingRepository::getActivePricingRules() {
    std::vector<PricingRule> rules;
    try {
        auto result = dbClient_->execSqlSync(
            "SELECT * FROM pricing_rules WHERE active = true ORDER BY created_at DESC");
        for (const auto& row : result) {
            PricingRule rule;
            rule.id = row["id"].as<std::string>();
            rule.name = row["name"].as<std::string>();
            rule.ruleType = row["rule_type"].as<std::string>();
            rule.description = row["description"].as<std::string>();
            rule.configuration = nlohmann::json::parse(row["configuration"].as<std::string>());
            rule.active = true;
            rules.push_back(rule);
        }
    } catch (const std::exception& e) {
        Logger::warn("Failed to get active pricing rules", {{"error", e.what()}});
    }
    return rules;
}

void PricingRepository::createPricingRule(const PricingRule& rule) {
    try {
        dbClient_->execSqlSync(
            "INSERT INTO pricing_rules (id, name, rule_type, description, configuration, active) "
            "VALUES ($1, $2, $3, $4, $5, $6) "
            "ON CONFLICT (id) DO UPDATE SET configuration = EXCLUDED.configuration",
            rule.id, rule.name, rule.ruleType, rule.description,
            rule.configuration.dump(), rule.active);
    } catch (const std::exception& e) {
        Logger::error("Failed to create pricing rule", {{"id", rule.id}, {"error", e.what()}});
    }
}

void PricingRepository::updatePricingRule(const PricingRule& rule) {
    createPricingRule(rule);
}

void PricingRepository::saveCouponUsage(const std::string& couponCode, const std::string& userId) {
    try {
        dbClient_->execSqlSync(
            "INSERT INTO coupon_usage (coupon_code, user_id) VALUES ($1, $2)",
            couponCode, userId);
    } catch (const std::exception& e) {
        Logger::warn("Failed to save coupon usage", {{"code", couponCode}});
    }
}

std::optional<PricingRule> PricingRepository::getCoupon(const std::string& code) {
    try {
        auto result = dbClient_->execSqlSync(
            "SELECT * FROM pricing_rules WHERE rule_type = 'coupon' AND active = true "
            "AND configuration->>'code' = $1", code);
        if (result.empty()) return std::nullopt;

        PricingRule rule;
        rule.id = result[0]["id"].as<std::string>();
        rule.name = result[0]["name"].as<std::string>();
        rule.ruleType = result[0]["rule_type"].as<std::string>();
        rule.description = result[0]["description"].as<std::string>();
        rule.configuration = nlohmann::json::parse(result[0]["configuration"].as<std::string>());
        rule.active = true;
        return rule;
    } catch (const std::exception& e) {
        Logger::warn("Failed to get coupon", {{"code", code}});
        return std::nullopt;
    }
}

void PricingRepository::updateEventPopularity(const std::string& eventId, double score) {
    try {
        dbClient_->execSqlSync(
            "UPDATE pricing_stats SET popularity_score = $1, updated_at = NOW() WHERE event_id = $2",
            score, eventId);
    } catch (const std::exception& e) {
        Logger::warn("Failed to update popularity", {{"eventId", eventId}});
    }
}

void PricingRepository::saveEventDate(const std::string& eventId,
                                        const std::chrono::system_clock::time_point& date) {
    try {
        dbClient_->execSqlSync(
            "UPDATE pricing_stats SET event_date = $1, updated_at = NOW() WHERE event_id = $2",
            std::chrono::duration_cast<std::chrono::microseconds>(date.time_since_epoch()).count(),
            eventId);
    } catch (const std::exception& e) {
        Logger::warn("Failed to save event date", {{"eventId", eventId}});
    }
}

std::optional<std::chrono::system_clock::time_point> PricingRepository::getEventDate(
    const std::string& eventId) {
    try {
        auto result = dbClient_->execSqlSync(
            "SELECT event_date FROM pricing_stats WHERE event_id = $1", eventId);
        if (result.empty() || result[0]["event_date"].isNull()) return std::nullopt;
        auto ts = result[0]["event_date"].as<long long>();
        return std::chrono::system_clock::time_point(std::chrono::microseconds(ts));
    } catch (const std::exception& e) {
        return std::nullopt;
    }
}
