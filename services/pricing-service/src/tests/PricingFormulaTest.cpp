#include <gtest/gtest.h>
#include "../algorithms/PricingFormula.h"
#include "../models/PriceRequest.h"
#include "../models/PricingStatistics.h"
#include "../models/PricingRule.h"
#include <chrono>

class PricingFormulaTest : public ::testing::Test {
protected:
    PricingFormula formula;
    PriceRequest request;
    PricingStatistics stats;
    std::vector<PricingRule> rules;
    double taxRate{0.18};
    std::chrono::system_clock::time_point futureDate;

    void SetUp() override {
        request.eventId = "event-1";
        request.seatType = "Standard";
        request.basePrice = 100.0;
        request.quantity = 1;

        futureDate = std::chrono::system_clock::now() + std::chrono::hours(24 * 30);
        stats.eventId = "event-1";
        stats.totalBookings = 500;
        stats.totalCapacity = 1000;
        stats.demandRatio = 0.5;
        stats.averagePrice = 100.0;
        stats.popularityScore = 0.5;
        stats.eventDate = futureDate;
    }
};

TEST_F(PricingFormulaTest, BasicCalculation) {
    auto bd = formula.calculate(request, stats, rules, taxRate);
    EXPECT_GT(bd.finalPrice, 0.0);
    EXPECT_DOUBLE_EQ(bd.basePrice, 100.0);
    EXPECT_DOUBLE_EQ(bd.seatMultiplier, 1.0);
}

TEST_F(PricingFormulaTest, VIPSeatMultiplier) {
    request.seatType = "VIP";
    auto bd = formula.calculate(request, stats, rules, taxRate);
    EXPECT_GT(bd.seatMultiplier, 1.0);
    EXPECT_DOUBLE_EQ(bd.seatMultiplier, 1.5);
}

TEST_F(PricingFormulaTest, EconomySeatMultiplier) {
    request.seatType = "Economy";
    auto bd = formula.calculate(request, stats, rules, taxRate);
    EXPECT_LT(bd.seatMultiplier, 1.0);
    EXPECT_DOUBLE_EQ(bd.seatMultiplier, 0.8);
}

TEST_F(PricingFormulaTest, HighDemandIncreasesPrice) {
    stats.demandRatio = 0.1;
    auto bdLow = formula.calculate(request, stats, rules, taxRate);
    stats.demandRatio = 0.9;
    auto bdHigh = formula.calculate(request, stats, rules, taxRate);
    EXPECT_GT(bdHigh.demandMultiplier, bdLow.demandMultiplier);
}

TEST_F(PricingFormulaTest, TimeMultiplierDecreasesWithTime) {
    stats.eventDate = std::chrono::system_clock::now() + std::chrono::hours(24 * 90);
    auto bdFar = formula.calculate(request, stats, rules, taxRate);
    
    stats.eventDate = std::chrono::system_clock::now() + std::chrono::hours(24);
    auto bdSoon = formula.calculate(request, stats, rules, taxRate);
    
    EXPECT_GT(bdSoon.timeMultiplier, bdFar.timeMultiplier);
}

TEST_F(PricingFormulaTest, EarlyBirdDiscount) {
    request.earlyBird = true;
    auto bd = formula.calculate(request, stats, rules, taxRate);
    EXPECT_GT(bd.discount, 0.0);
}

TEST_F(PricingFormulaTest, LoyaltyDiscount) {
    request.loyaltyMember = true;
    auto bd = formula.calculate(request, stats, rules, taxRate);
    EXPECT_GT(bd.discount, 0.0);
}

TEST_F(PricingFormulaTest, CouponDiscount) {
    PricingRule coupon;
    coupon.id = "coupon-1";
    coupon.name = "Summer Sale";
    coupon.ruleType = "coupon";
    coupon.active = true;
    coupon.configuration = {{"code", "SUMMER20"}, {"discountPercent", 20}};
    rules.push_back(coupon);
    request.couponCode = "SUMMER20";

    auto bd = formula.calculate(request, stats, rules, taxRate);
    EXPECT_GT(bd.discount, 0.0);
}

TEST_F(PricingFormulaTest, TaxApplied) {
    auto bd = formula.calculate(request, stats, rules, 0.18);
    EXPECT_GT(bd.tax, 0.0);
    
    double expectedTax = bd.subtotal * 0.18;
    EXPECT_NEAR(bd.tax, expectedTax, 0.01);
}

TEST_F(PricingFormulaTest, PreviewNoDiscount) {
    auto bd = formula.preview(request, stats);
    EXPECT_DOUBLE_EQ(bd.discount, 0.0);
    EXPECT_DOUBLE_EQ(bd.tax, 0.0);
}

TEST_F(PricingFormulaTest, HighPopularityIncreasesPrice) {
    stats.popularityScore = 0.1;
    auto bdLow = formula.calculate(request, stats, rules, taxRate);
    stats.popularityScore = 1.0;
    auto bdHigh = formula.calculate(request, stats, rules, taxRate);
    EXPECT_GT(bdHigh.popularityMultiplier, bdLow.popularityMultiplier);
}
