#pragma once
#include "../models/PriceRequest.h"
#include "../models/PriceResponse.h"
#include "../models/PricingRule.h"
#include "../models/PricingStatistics.h"
#include <string>
#include <vector>

class PricingFormula {
public:
    PriceBreakdown calculate(const PriceRequest& request,
                              const PricingStatistics& stats,
                              const std::vector<PricingRule>& rules,
                              double defaultTaxRate);

    PriceBreakdown preview(const PriceRequest& request,
                            const PricingStatistics& stats);

private:
    double computeDemandMultiplier(double demandRatio) const;
    double computeTimeMultiplier(const std::chrono::system_clock::time_point& eventDate) const;
    double computeSeatMultiplier(const std::string& seatType, const std::vector<PricingRule>& rules) const;
    double computePopularityMultiplier(double popularityScore) const;
    double computeDiscounts(const PriceRequest& request, const std::vector<PricingRule>& rules) const;
    double computeTaxes(double subtotal, double taxRate) const;

    static constexpr std::pair<const char*, double> DEFAULT_SEAT_MULTIPLIERS[] = {
        {"VIP", 1.5}, {"Premium", 1.2}, {"Standard", 1.0}, {"Economy", 0.8}
    };
};
