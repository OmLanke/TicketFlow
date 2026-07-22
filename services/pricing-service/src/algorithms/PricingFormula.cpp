#include "PricingFormula.h"
#include "../utils/Logger.h"
#include <cmath>
#include <algorithm>
#include <chrono>
#include <ranges>

PriceBreakdown PricingFormula::calculate(const PriceRequest& request,
                                          const PricingStatistics& stats,
                                          const std::vector<PricingRule>& rules,
                                          double defaultTaxRate) {
    PriceBreakdown bd;
    bd.basePrice = request.basePrice;

    bd.demandMultiplier = computeDemandMultiplier(stats.demandRatio);
    bd.timeMultiplier = computeTimeMultiplier(stats.eventDate);
    bd.seatMultiplier = computeSeatMultiplier(request.seatType, rules);
    bd.popularityMultiplier = computePopularityMultiplier(stats.popularityScore);

    double preDiscount = bd.basePrice * bd.demandMultiplier * bd.timeMultiplier
                         * bd.seatMultiplier * bd.popularityMultiplier;
    bd.subtotal = preDiscount;

    bd.discount = computeDiscounts(request, rules);
    double afterDiscount = std::max(0.0, preDiscount - bd.discount);

    bd.tax = computeTaxes(afterDiscount, defaultTaxRate);
    bd.finalPrice = afterDiscount + bd.tax;

    Logger::info("Price calculated", {
        {"eventId", request.eventId},
        {"basePrice", bd.basePrice},
        {"finalPrice", bd.finalPrice},
        {"seatMultiplier", bd.seatMultiplier},
        {"demandMultiplier", bd.demandMultiplier}
    });

    return bd;
}

PriceBreakdown PricingFormula::preview(const PriceRequest& request,
                                        const PricingStatistics& stats) {
    PriceBreakdown bd;
    bd.basePrice = request.basePrice;
    bd.demandMultiplier = computeDemandMultiplier(stats.demandRatio);
    bd.timeMultiplier = computeTimeMultiplier(stats.eventDate);
    bd.seatMultiplier = computeSeatMultiplier(request.seatType, {});
    bd.popularityMultiplier = computePopularityMultiplier(stats.popularityScore);

    double preDiscount = bd.basePrice * bd.demandMultiplier * bd.timeMultiplier
                         * bd.seatMultiplier * bd.popularityMultiplier;
    bd.subtotal = preDiscount;
    bd.finalPrice = preDiscount;

    return bd;
}

double PricingFormula::computeDemandMultiplier(double demandRatio) const {
    demandRatio = std::clamp(demandRatio, 0.0, 1.0);
    return 0.8 + 1.2 / (1.0 + std::exp(-6.0 * (demandRatio - 0.5)));
}

double PricingFormula::computeTimeMultiplier(
    const std::chrono::system_clock::time_point& eventDate) const {
    auto now = std::chrono::system_clock::now();
    if (eventDate <= now) return 2.0;

    auto daysUntil = std::chrono::duration_cast<std::chrono::hours>(eventDate - now).count() / 24.0;
    daysUntil = std::max(0.0, daysUntil);

    if (daysUntil >= 90) return 0.9;
    if (daysUntil >= 30) return 1.0;
    if (daysUntil >= 14) return 1.1;
    if (daysUntil >= 7) return 1.3;
    if (daysUntil >= 3) return 1.4;
    if (daysUntil >= 1) return 1.6;
    return 2.0;
}

double PricingFormula::computeSeatMultiplier(
    const std::string& seatType, const std::vector<PricingRule>& rules) const {
    for (const auto& rule : rules) {
        if (rule.ruleType == "seat_multiplier" && rule.active) {
            auto config = rule.configuration;
            if (config.contains(seatType)) {
                return config[seatType].get<double>();
            }
        }
    }

    for (const auto& [type, mult] : DEFAULT_SEAT_MULTIPLIERS) {
        if (seatType == type) return mult;
    }

    return 1.0;
}

double PricingFormula::computePopularityMultiplier(double popularityScore) const {
    return 0.9 + std::clamp(popularityScore, 0.0, 1.0) * 0.6;
}

double PricingFormula::computeDiscounts(const PriceRequest& request,
                                         const std::vector<PricingRule>& rules) const {
    double totalDiscount = 0.0;

    if (request.earlyBird) {
        totalDiscount += request.basePrice * 0.15;
    }

    if (request.loyaltyMember) {
        totalDiscount += request.basePrice * 0.10;
    }

    if (request.couponCode) {
        for (const auto& rule : rules) {
            if (rule.ruleType == "coupon" && rule.active) {
                auto config = rule.configuration;
                if (config.contains("code") && config["code"].get<std::string>() == *request.couponCode) {
                    if (config.contains("discountPercent")) {
                        totalDiscount += request.basePrice * config["discountPercent"].get<double>() / 100.0;
                    } else if (config.contains("discountAmount")) {
                        totalDiscount += config["discountAmount"].get<double>();
                    }
                }
            }
        }
    }

    return std::min(totalDiscount, request.basePrice * 0.50);
}

double PricingFormula::computeTaxes(double subtotal, double taxRate) const {
    return subtotal * taxRate;
}
