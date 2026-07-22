#pragma once
#include <librdkafka/rdkafkacpp.h>
#include <nlohmann/json.hpp>
#include <memory>
#include <string>
#include <atomic>

using json = nlohmann::json;

class KafkaProducer {
public:
    explicit KafkaProducer(const std::string& brokers);
    ~KafkaProducer();

    bool send(const std::string& topic, const std::string& key, const json& payload);
    bool sendEvent(const std::string& eventType, const json& data);
    void flush(int timeoutMs = 5000);

private:
    std::unique_ptr<RdKafka::Producer> producer_;
    std::string defaultTopic_;
    std::atomic<uint64_t> msgId_{0};
};
