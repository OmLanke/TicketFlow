#pragma once
#include <librdkafka/rdkafkacpp.h>
#include <nlohmann/json.hpp>
#include <functional>
#include <string>
#include <unordered_map>
#include <memory>
#include <atomic>
#include <thread>

using json = nlohmann::json;
using MessageHandler = std::function<void(const json&)>;

class KafkaConsumer {
public:
    KafkaConsumer(const std::string& brokers, const std::string& groupId,
                  const std::string& autoOffsetReset = "earliest");
    ~KafkaConsumer();

    void subscribe(const std::vector<std::string>& topics);
    void registerHandler(const std::string& eventType, MessageHandler handler);
    void start();
    void stop();
    bool isRunning() const noexcept { return running_.load(); }

private:
    void consumeLoop();
    void handleMessage(RdKafka::Message& msg);
    void handleDLQ(const std::string& topic, const json& payload);
    
    std::unique_ptr<RdKafka::KafkaConsumer> consumer_;
    std::unique_ptr<RdKafka::Producer> dlqProducer_;
    std::unordered_map<std::string, MessageHandler> handlers_;
    std::atomic<bool> running_{false};
    std::unique_ptr<std::thread> consumerThread_;
    std::string brokers_;
    std::string groupId_;
    std::string autoOffsetReset_;
    
    static constexpr size_t MAX_RETRIES = 3;
    static constexpr auto RETRY_BACKOFF_MS = std::chrono::milliseconds(100);
};
