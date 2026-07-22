#pragma once
#include <string>
#include <cstdlib>
#include <optional>

struct Config {
    uint16_t servicePort{3007};
    std::string dbConnectionString;
    std::string kafkaBootstrapServers{"localhost:9093"};
    std::string kafkaConsumerGroupId{"search-service"};
    std::string logLevel{"info"};
    std::string otelServiceName{"search-service"};
    std::string otelEndpoint;
    std::string kafkaAutoOffsetReset{"earliest"};
    std::string redisUrl;

    static Config& instance() {
        static Config cfg;
        return cfg;
    }

    static uint16_t envU16(const char* key, uint16_t fallback) {
        auto* val = std::getenv(key);
        return val ? static_cast<uint16_t>(std::stoul(val)) : fallback;
    }

    static std::string env(const char* key, const std::string& fallback) {
        auto* val = std::getenv(key);
        return val ? std::string(val) : fallback;
    }

    static std::optional<std::string> envOpt(const char* key) {
        auto* val = std::getenv(key);
        return val ? std::make_optional(std::string(val)) : std::nullopt;
    }

private:
    Config() {
        servicePort = envU16("SERVICE_PORT", 3007);
        dbConnectionString = env("DB_CONNECTION_STRING", "postgresql://postgres:postgres@localhost:5432/ticketflow_search");
        kafkaBootstrapServers = env("KAFKA_BOOTSTRAP_SERVERS", "localhost:9093");
        kafkaConsumerGroupId = env("KAFKA_CONSUMER_GROUP_ID", "search-service");
        logLevel = env("LOG_LEVEL", "info");
        otelServiceName = env("OTEL_SERVICE_NAME", "search-service");
        kafkaAutoOffsetReset = env("KAFKA_AUTO_OFFSET_RESET", "earliest");
        redisUrl = env("REDIS_URL", "");
        if (auto o = envOpt("OTEL_ENDPOINT")) otelEndpoint = *o;
    }
};
