#pragma once
#include <librdkafka/rdkafkacpp.h>
#include <nlohmann/json.hpp>
#include <memory>
#include <string>

using json = nlohmann::json;

class KafkaProducer {
public:
    explicit KafkaProducer(const std::string& brokers);
    ~KafkaProducer();
    bool send(const std::string& topic, const std::string& key, const json& payload);
    void flush(int timeoutMs = 5000);
private:
    std::unique_ptr<RdKafka::Producer> producer_;
};
