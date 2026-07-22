#include <drogon/drogon.h>
#include "config/Config.h"
#include "utils/Logger.h"
#include "utils/Metrics.h"
#include "utils/Tracer.h"
#include "controllers/SearchController.h"
#include "controllers/HealthController.h"
#include "services/SearchService.h"
#include "services/SearchIndex.h"
#include "repositories/SearchRepository.h"
#include "kafka/KafkaConsumer.h"
#include "kafka/KafkaProducer.h"
#include <csignal>
#include <memory>

using namespace drogon;

std::shared_ptr<KafkaConsumer> gConsumer;
std::shared_ptr<SearchService> gSearchService;
std::shared_ptr<SearchIndex> gSearchIndex;
std::shared_ptr<SearchRepository> gRepository;
std::shared_ptr<KafkaProducer> gProducer;
bool gRunning = true;

void signalHandler(int signal) {
    Logger::info("Shutdown signal received", {{"signal", signal}});
    gRunning = false;
    if (gConsumer) gConsumer->stop();
    app().quit();
}

int main() {
    auto& cfg = Config::instance();
    
    Logger::init(cfg.otelServiceName, cfg.logLevel);
    
    Tracer::init(cfg.otelServiceName, cfg.otelEndpoint);
    
    Logger::info("Starting search-service", {
        {"port", cfg.servicePort},
        {"kafka", cfg.kafkaBootstrapServers}
    });
    
    Metrics::init(cfg.servicePort);
    
    gRepository = std::make_shared<SearchRepository>(cfg.dbConnectionString);
    gSearchIndex = std::make_shared<SearchIndex>();
    gProducer = std::make_shared<KafkaProducer>(cfg.kafkaBootstrapServers);
    
    gSearchService = std::make_shared<SearchService>(gSearchIndex, gRepository, gProducer);
    gSearchService->rebuildIndex();
    
    gConsumer = std::make_shared<KafkaConsumer>(
        cfg.kafkaBootstrapServers, cfg.kafkaConsumerGroupId, cfg.kafkaAutoOffsetReset);
    
    gConsumer->registerHandler("ticketflow.event.created", [](const json& msg) {
        gSearchService->handleEventCreated(msg);
    });
    gConsumer->registerHandler("ticketflow.event.updated", [](const json& msg) {
        gSearchService->handleEventUpdated(msg);
    });
    gConsumer->registerHandler("ticketflow.event.deleted", [](const json& msg) {
        gSearchService->handleEventDeleted(msg);
    });
    
    gConsumer->subscribe({
        "ticketflow.event.created",
        "ticketflow.event.updated",
        "ticketflow.event.deleted"
    });
    gConsumer->start();
    
    auto searchController = std::make_shared<SearchController>(gSearchService);
    auto healthController = std::make_shared<HealthController>();
    
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    app().registerController(searchController);
    app().registerController(healthController);
    app().addListener("0.0.0.0", cfg.servicePort);
    app().setClientMaxBodySize(10 * 1024 * 1024);
    app().setIdleConnectionTimeout(120);
    app().enableServerHeader(false);
    
    Logger::info("search-service running on port " + std::to_string(cfg.servicePort));
    
    app().run();
    
    Logger::info("search-service stopped gracefully");
    return 0;
}
