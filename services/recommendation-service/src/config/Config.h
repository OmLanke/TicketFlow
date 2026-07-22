#pragma once
#include <string>
#include <cstdlib>
#include <optional>

struct Config {
    uint16_t servicePort{3009};
    std::string dbConnectionString;
    std::string kafkaBootstrapServers{"localhost:9093"};
    std::string kafkaConsumerGroupId{"recommendation-service"};
    std::string logLevel{"info"};
    std::string otelServiceName{"recommendation-service"};
    std::string otelEndpoint;
    std::string kafkaAutoOffsetReset{"earliest"};
    double hybridWeightPopularity{0.3};
    double hybridWeightContent{0.4};
    double hybridWeightCollaborative{0.3};
    int recommendationCacheTtl{300};

    static Config& instance() {
        static Config cfg;
        return cfg;
    }

private:
    Config() {
        servicePort = envU16("SERVICE_PORT", 3009);
        dbConnectionString = env("DB_CONNECTION_STRING", "postgresql://postgres:postgres@localhost:5432/ticketflow_recommendations");
        kafkaBootstrapServers = env("KAFKA_BOOTSTRAP_SERVERS", "localhost:9093");
        kafkaConsumerGroupId = env("KAFKA_CONSUMER_GROUP_ID", "recommendation-service");
        logLevel = env("LOG_LEVEL", "info");
        otelServiceName = env("OTEL_SERVICE_NAME", "recommendation-service");
        kafkaAutoOffsetReset = env("KAFKA_AUTO_OFFSET_RESET", "earliest");
        hybridWeightPopularity = envDouble("HYBRID_WEIGHT_POPULARITY", 0.3);
        hybridWeightContent = envDouble("HYBRID_WEIGHT_CONTENT", 0.4);
        hybridWeightCollaborative = envDouble("HYBRID_WEIGHT_COLLABORATIVE", 0.3);
        recommendationCacheTtl = envInt("RECOMMENDATION_CACHE_TTL", 300);
        if (auto o = envOpt("OTEL_ENDPOINT")) otelEndpoint = *o;
    }

    static uint16_t envU16(const char* key, uint16_t fallback) {
        auto* val = std::getenv(key); return val ? static_cast<uint16_t>(std::stoul(val)) : fallback;
    }
    static double envDouble(const char* key, double fallback) {
        auto* val = std::getenv(key); return val ? std::stod(val) : fallback;
    }
    static int envInt(const char* key, int fallback) {
        auto* val = std::getenv(key); return val ? std::stoi(val) : fallback;
    }
    static std::string env(const char* key, const std::string& fallback) {
        auto* val = std::getenv(key); return val ? std::string(val) : fallback;
    }
    static std::optional<std::string> envOpt(const char* key) {
        auto* val = std::getenv(key); return val ? std::make_optional(std::string(val)) : std::nullopt;
    }
};
