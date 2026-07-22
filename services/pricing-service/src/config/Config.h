#pragma once
#include <string>
#include <cstdlib>
#include <optional>

struct Config {
    uint16_t servicePort{3008};
    std::string dbConnectionString;
    std::string kafkaBootstrapServers{"localhost:9093"};
    std::string kafkaConsumerGroupId{"pricing-service"};
    std::string logLevel{"info"};
    std::string otelServiceName{"pricing-service"};
    std::string otelEndpoint;
    std::string kafkaAutoOffsetReset{"earliest"};
    double defaultTaxRate{0.18};
    double defaultDiscountMax{0.50};

    static Config& instance() {
        static Config cfg;
        return cfg;
    }

private:
    Config() {
        servicePort = envU16("SERVICE_PORT", 3008);
        dbConnectionString = env("DB_CONNECTION_STRING", "postgresql://postgres:postgres@localhost:5432/ticketflow_pricing");
        kafkaBootstrapServers = env("KAFKA_BOOTSTRAP_SERVERS", "localhost:9093");
        kafkaConsumerGroupId = env("KAFKA_CONSUMER_GROUP_ID", "pricing-service");
        logLevel = env("LOG_LEVEL", "info");
        otelServiceName = env("OTEL_SERVICE_NAME", "pricing-service");
        kafkaAutoOffsetReset = env("KAFKA_AUTO_OFFSET_RESET", "earliest");
        defaultTaxRate = envDouble("DEFAULT_TAX_RATE", 0.18);
        defaultDiscountMax = envDouble("DEFAULT_DISCOUNT_MAX", 0.50);
        if (auto o = envOpt("OTEL_ENDPOINT")) otelEndpoint = *o;
    }

    static uint16_t envU16(const char* key, uint16_t fallback) {
        auto* val = std::getenv(key);
        return val ? static_cast<uint16_t>(std::stoul(val)) : fallback;
    }

    static double envDouble(const char* key, double fallback) {
        auto* val = std::getenv(key);
        return val ? std::stod(val) : fallback;
    }

    static std::string env(const char* key, const std::string& fallback) {
        auto* val = std::getenv(key);
        return val ? std::string(val) : fallback;
    }

    static std::optional<std::string> envOpt(const char* key) {
        auto* val = std::getenv(key);
        return val ? std::make_optional(std::string(val)) : std::nullopt;
    }
};
