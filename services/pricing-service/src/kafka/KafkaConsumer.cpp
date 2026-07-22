#include "KafkaConsumer.h"
#include "../utils/Logger.h"
#include <thread>
#include <chrono>

KafkaConsumer::KafkaConsumer(const std::string& brokers, const std::string& groupId,
                              const std::string& autoOffsetReset)
    : brokers_(brokers), groupId_(groupId), autoOffsetReset_(autoOffsetReset) {
    auto conf = std::unique_ptr<RdKafka::Conf>(RdKafka::Conf::create(RdKafka::Conf::CONF_GLOBAL));
    std::string errstr;
    conf->set("bootstrap.servers", brokers_, errstr);
    conf->set("group.id", groupId_, errstr);
    conf->set("auto.offset.reset", autoOffsetReset_, errstr);
    conf->set("enable.auto.commit", "true", errstr);
    conf->set("max.poll.interval.ms", "300000", errstr);
    consumer_.reset(RdKafka::KafkaConsumer::create(conf.get(), errstr));
    if (!consumer_) throw std::runtime_error("Kafka consumer creation failed: " + errstr);

    auto dlqConf = std::unique_ptr<RdKafka::Conf>(RdKafka::Conf::create(RdKafka::Conf::CONF_GLOBAL));
    dlqConf->set("bootstrap.servers", brokers_, errstr);
    dlqProducer_.reset(RdKafka::Producer::create(dlqConf.get(), errstr));

    Logger::info("Kafka consumer created", {{"brokers", brokers_}, {"groupId", groupId_}});
}

KafkaConsumer::~KafkaConsumer() { stop(); }

void KafkaConsumer::subscribe(const std::vector<std::string>& topics) {
    auto err = consumer_->subscribe(topics);
    if (err != RdKafka::ERR_NO_ERROR)
        throw std::runtime_error("Kafka subscribe failed: " + RdKafka::err2str(err));
    Logger::info("Subscribed to topics", {{"topics", json(topics).dump()}});
}

void KafkaConsumer::registerHandler(const std::string& eventType, MessageHandler handler) {
    handlers_[eventType] = std::move(handler);
}

void KafkaConsumer::start() {
    running_ = true;
    consumerThread_ = std::make_unique<std::thread>(&KafkaConsumer::consumeLoop, this);
}

void KafkaConsumer::stop() {
    running_ = false;
    if (consumerThread_ && consumerThread_->joinable()) consumerThread_->join();
    if (consumer_) consumer_->close();
    if (dlqProducer_) dlqProducer_->flush(5000);
    Logger::info("Kafka consumer stopped");
}

void KafkaConsumer::consumeLoop() {
    Logger::info("Consumer loop started");
    while (running_) {
        auto* msg = consumer_->consume(1000);
        if (!msg) continue;
        switch (msg->err()) {
            case RdKafka::ERR_NO_ERROR: handleMessage(*msg); break;
            case RdKafka::ERR__TIMED_OUT: break;
            case RdKafka::ERR__PARTITION_EOF: break;
            default: Logger::warn("Consume error", {{"error", RdKafka::err2str(msg->err())}});
        }
        delete msg;
    }
}

void KafkaConsumer::handleMessage(RdKafka::Message& msg) {
    if (!msg.payload()) return;
    try {
        auto payload = std::string(static_cast<const char*>(msg.payload()), msg.len());
        auto j = json::parse(payload);
        std::string eventType = j.value("eventType", "");
        auto it = handlers_.find(eventType);
        if (it != handlers_.end()) {
            it->second(j);
            Logger::info("Processed event", {{"eventType", eventType}, {"topic", msg.topic_name()}});
        }
    } catch (const std::exception& e) {
        Logger::error("Error processing message", {{"error", e.what()}});
        handleDLQ(msg.topic_name(), {{"error", e.what()}});
    }
}

void KafkaConsumer::handleDLQ(const std::string& topic, const json& payload) {
    if (!dlqProducer_) return;
    std::string dlqTopic = topic + ".DLT";
    auto message = payload.dump();
    dlqProducer_->produce(dlqTopic, RdKafka::Topic::PARTITION_UA,
        RdKafka::Producer::RK_MSG_COPY, const_cast<char*>(message.data()), message.size(), nullptr, 0, 0, nullptr);
    dlqProducer_->poll(0);
}
