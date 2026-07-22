#include "PricingService.h"
#include "../utils/Logger.h"
#include "../utils/Metrics.h"
#include "../utils/Tracer.h"
#include <chrono>
#include <sstream>
#include <iomanip>

PricingService::PricingService(std::shared_ptr<PricingRepository> repo)
    : repo_(std::move(repo)) {}

PricingStatistics PricingService::getOrCreateStats(const std::string& eventId) {
    auto stats = repo_->getPricingStats(eventId);
    if (stats) return *stats;

    PricingStatistics s;
    s.eventId = eventId;
    s.totalCapacity = 1000;
    s.eventDate = std::chrono::system_clock::now() + std::chrono::hours(24 * 30);
    return s;
}

PriceResponse PricingService::calculatePrice(const PriceRequest& request) {
    Tracer::Span span;

    auto stats = getOrCreateStats(request.eventId);
    auto rules = repo_->getActivePricingRules();

    if (request.basePrice <= 0) {
        stats.averagePrice = 49.99;
    }

    auto& cfg = Config::instance();
    auto breakdown = formula_.calculate(request, stats, rules, cfg.defaultTaxRate);

    PriceResponse resp;
    resp.eventId = request.eventId;
    resp.seatType = request.seatType;
    resp.breakdown = breakdown;

    auto now = std::chrono::system_clock::now();
    auto tt = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::gmtime(&tt), "%Y-%m-%dT%H:%M:%SZ");
    resp.calculatedAt = ss.str();

    Metrics::instance().incrementPricingCalculations(request.seatType);

    Logger::info("Price calculated", {
        {"eventId", request.eventId},
        {"seatType", request.seatType},
        {"finalPrice", breakdown.finalPrice}
    });

    return resp;
}

PriceResponse PricingService::previewPrice(const PriceRequest& request) {
    auto stats = getOrCreateStats(request.eventId);
    auto breakdown = formula_.preview(request, stats);

    PriceResponse resp;
    resp.eventId = request.eventId;
    resp.seatType = request.seatType;
    resp.breakdown = breakdown;

    auto now = std::chrono::system_clock::now();
    auto tt = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::gmtime(&tt), "%Y-%m-%dT%H:%M:%SZ");
    resp.calculatedAt = ss.str();

    return resp;
}

std::vector<PricingRule> PricingService::getRules() {
    return repo_->getPricingRules();
}

void PricingService::handleBookingInitiated(const json& eventData) {
    std::string eventId;
    if (eventData.contains("eventId")) eventId = eventData["eventId"].get<std::string>();
    else if (eventData.contains("id")) eventId = eventData["id"].get<std::string>();
    if (eventId.empty()) return;

    double price = eventData.value("price", 0.0);
    repo_->updatePricingStats(eventId, 1, price);
    Logger::info("Handled booking.initiated", {{"eventId", eventId}});
}

void PricingService::handleBookingCancelled(const json& eventData) {
    std::string eventId;
    if (eventData.contains("eventId")) eventId = eventData["eventId"].get<std::string>();
    if (eventId.empty()) return;

    repo_->updatePricingStats(eventId, -1, 0.0);
    Logger::info("Handled booking.cancelled", {{"eventId", eventId}});
}

void PricingService::handlePaymentProcessed(const json& eventData) {
    std::string eventId;
    if (eventData.contains("eventId")) eventId = eventData["eventId"].get<std::string>();
    if (eventId.empty()) return;

    double popularity = eventData.value("popularityScore", 0.0);
    if (popularity > 0) {
        repo_->updateEventPopularity(eventId, popularity);
    }
    Logger::info("Handled payment.processed", {{"eventId", eventId}});
}

void PricingService::handleEventUpdated(const json& eventData) {
    std::string eventId;
    if (eventData.contains("id")) eventId = eventData["id"].get<std::string>();
    else if (eventData.contains("eventId")) eventId = eventData["eventId"].get<std::string>();
    if (eventId.empty()) return;

    if (eventData.contains("date")) {
        auto dateStr = eventData["date"].get<std::string>();
        std::tm tm = {};
        std::stringstream ss(dateStr);
        ss >> std::get_time(&tm, "%Y-%m-%d");
        if (!ss.fail()) {
            auto tp = std::chrono::system_clock::from_time_t(std::mktime(&tm));
            repo_->saveEventDate(eventId, tp);
        }
    }

    double popularity = eventData.value("popularityScore", 0.0);
    if (popularity > 0) {
        repo_->updateEventPopularity(eventId, popularity);
    }

    Logger::info("Handled event.updated", {{"eventId", eventId}});
}
