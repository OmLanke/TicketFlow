#pragma once
#include "../algorithms/PricingFormula.h"
#include "../repositories/PricingRepository.h"
#include "../models/PriceRequest.h"
#include "../models/PriceResponse.h"
#include "../models/PricingRule.h"
#include "../config/Config.h"
#include <nlohmann/json.hpp>
#include <memory>

using json = nlohmann::json;
#include <vector>

class PricingService {
public:
    PricingService(std::shared_ptr<PricingRepository> repo);

    PriceResponse calculatePrice(const PriceRequest& request);
    PriceResponse previewPrice(const PriceRequest& request);
    std::vector<PricingRule> getRules();

    void handleBookingInitiated(const json& eventData);
    void handleBookingCancelled(const json& eventData);
    void handlePaymentProcessed(const json& eventData);
    void handleEventUpdated(const json& eventData);

private:
    std::shared_ptr<PricingRepository> repo_;
    PricingFormula formula_;
    PricingStatistics getOrCreateStats(const std::string& eventId);
};
