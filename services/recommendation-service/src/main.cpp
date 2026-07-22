#include <drogon/drogon.h>
#include "config/Config.h"
#include "utils/Logger.h"
#include "utils/Metrics.h"
#include "utils/Tracer.h"
#include "controllers/RecommendationController.h"
#include "controllers/HealthController.h"
#include "services/RecommendationService.h"
#include "repositories/RecommendationRepository.h"
#include "kafka/KafkaConsumer.h"
#include <csignal>
#include <memory>

using namespace drogon;

std::shared_ptr<KafkaConsumer> gConsumer;
std::shared_ptr<RecommendationService> gService;

void signalHandler(int signal) {
    Logger::info("Shutdown signal received", {{"signal", signal}});
    if (gConsumer) gConsumer->stop();
    app().quit();
}

int main() {
    auto& cfg = Config::instance();
    Logger::init(cfg.otelServiceName, cfg.logLevel);
    Tracer::init(cfg.otelServiceName, cfg.otelEndpoint);

    Logger::info("Starting recommendation-service", {{"port", cfg.servicePort}});
    Metrics::init(cfg.servicePort);

    auto repo = std::make_shared<RecommendationRepository>(cfg.dbConnectionString);
    gService = std::make_shared<RecommendationService>(repo);
    gService->rebuildModels();

    gConsumer = std::make_shared<KafkaConsumer>(
        cfg.kafkaBootstrapServers, cfg.kafkaConsumerGroupId, cfg.kafkaAutoOffsetReset);

    gConsumer->registerHandler("ticketflow.booking.confirmed",
        [](const json& m) { gService->handleBookingConfirmed(m); });
    gConsumer->registerHandler("ticketflow.search.performed",
        [](const json& m) { gService->handleSearchPerformed(m); });
    gConsumer->registerHandler("ticketflow.user.registered",
        [](const json& m) { gService->handleUserRegistered(m); });
    gConsumer->registerHandler("ticketflow.event.created",
        [](const json& m) { gService->handleEventCreated(m); });

    gConsumer->subscribe({
        "ticketflow.booking.confirmed",
        "ticketflow.search.performed",
        "ticketflow.user.registered",
        "ticketflow.event.created"
    });
    gConsumer->start();

    app().registerController(std::make_shared<RecommendationController>(gService));
    app().registerController(std::make_shared<HealthController>());
    app().addListener("0.0.0.0", cfg.servicePort);
    app().setClientMaxBodySize(10 * 1024 * 1024);
    app().enableServerHeader(false);

    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);

    Logger::info("recommendation-service running on port " + std::to_string(cfg.servicePort));
    app().run();
    Logger::info("recommendation-service stopped gracefully");
    return 0;
}
