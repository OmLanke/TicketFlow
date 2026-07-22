#pragma once
#include "../models/PricingStatistics.h"
#include "../models/PricingRule.h"
#include <drogon/orm/DbClient.h>
#include <optional>
#include <vector>
#include <memory>
#include <string>

class PricingRepository {
public:
    explicit PricingRepository(const std::string& connectionString);

    void savePricingStats(const PricingStatistics& stats);
    std::optional<PricingStatistics> getPricingStats(const std::string& eventId);
    void updatePricingStats(const std::string& eventId, int bookingsDelta, double price);

    std::vector<PricingRule> getPricingRules();
    std::vector<PricingRule> getActivePricingRules();
    void createPricingRule(const PricingRule& rule);
    void updatePricingRule(const PricingRule& rule);

    void saveCouponUsage(const std::string& couponCode, const std::string& userId);
    std::optional<PricingRule> getCoupon(const std::string& code);
    void updateEventPopularity(const std::string& eventId, double score);

    void saveEventDate(const std::string& eventId, const std::chrono::system_clock::time_point& date);
    std::optional<std::chrono::system_clock::time_point> getEventDate(const std::string& eventId);

private:
    std::shared_ptr<drogon::orm::DbClient> dbClient_;
    void createTables();
};
