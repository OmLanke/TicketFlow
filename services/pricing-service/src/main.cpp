#include <drogon/drogon.h>
#include "config/Config.h"
#include "utils/Logger.h"
#include "utils/Metrics.h"
#include "utils/Tracer.h"
#include "controllers/PricingController.h"
#include "controllers/HealthController.h"
#include "services/PricingService.h"
#include "repositories/PricingRepository.h"
#include "kafka/KafkaConsumer.h"
#include <csignal>
#include <memory>

using namespace drogon;

std::shared_ptr<KafkaConsumer> gConsumer;
std::shared_ptr<PricingService> gService;

void signalHandler(int signal) {
    Logger::info("Shutdown signal received", {{"signal", signal}});
    if (gConsumer) gConsumer->stop();
    app().quit();
}

int main() {
    auto& cfg = Config::instance();
    Logger::init(cfg.otelServiceName, cfg.logLevel);
    Tracer::init(cfg.otelServiceName, cfg.otelEndpoint);

    Logger::info("Starting pricing-service", {{"port", cfg.servicePort}});
    Metrics::init(cfg.servicePort);

    auto repo = std::make_shared<PricingRepository>(cfg.dbConnectionString);
    gService = std::make_shared<PricingService>(repo);

    gConsumer = std::make_shared<KafkaConsumer>(
        cfg.kafkaBootstrapServers, cfg.kafkaConsumerGroupId, cfg.kafkaAutoOffsetReset);

    gConsumer->registerHandler("ticketflow.booking.initiated",
        [](const json& m) { gService->handleBookingInitiated(m); });
    gConsumer->registerHandler("ticketflow.booking.cancelled",
        [](const json& m) { gService->handleBookingCancelled(m); });
    gConsumer->registerHandler("ticketflow.payment.processed",
        [](const json& m) { gService->handlePaymentProcessed(m); });
    gConsumer->registerHandler("ticketflow.event.updated",
        [](const json& m) { gService->handleEventUpdated(m); });

    gConsumer->subscribe({
        "ticketflow.booking.initiated",
        "ticketflow.booking.cancelled",
        "ticketflow.payment.processed",
        "ticketflow.event.updated"
    });
    gConsumer->start();

    app().registerController(std::make_shared<PricingController>(gService));
    app().registerController(std::make_shared<HealthController>());
    app().addListener("0.0.0.0", cfg.servicePort);
    app().setClientMaxBodySize(10 * 1024 * 1024);
    app().enableServerHeader(false);

    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);

    Logger::info("pricing-service running on port " + std::to_string(cfg.servicePort));
    app().run();
    Logger::info("pricing-service stopped gracefully");
    return 0;
}
