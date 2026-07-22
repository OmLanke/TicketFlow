#include "KafkaConsumer.h"
#include "../utils/Logger.h"
#include "../config/Config.h"
#include <thread>
#include <chrono>
#include <sstream>

KafkaConsumer::KafkaConsumer(const std::string& brokers, const std::string& groupId,
                              const std::string& autoOffsetReset)
    : brokers_(brokers), groupId_(groupId), autoOffsetReset_(autoOffsetReset) {
    
    auto conf = std::unique_ptr<RdKafka::Conf>(
        RdKafka::Conf::create(RdKafka::Conf::CONF_GLOBAL));
    
    std::string errstr;
    
    conf->set("bootstrap.servers", brokers_, errstr);
    conf->set("group.id", groupId_, errstr);
    conf->set("auto.offset.reset", autoOffsetReset_, errstr);
    conf->set("enable.auto.commit", "true", errstr);
    conf->set("auto.commit.interval.ms", "5000", errstr);
    conf->set("max.poll.interval.ms", "300000", errstr);
    conf->set("session.timeout.ms", "30000", errstr);
    conf->set("heartbeat.interval.ms", "10000", errstr);
    
    consumer_.reset(RdKafka::KafkaConsumer::create(conf.get(), errstr));
    if (!consumer_) {
        Logger::error("Failed to create Kafka consumer", {{"error", errstr}});
        throw std::runtime_error("Kafka consumer creation failed: " + errstr);
    }
    
    auto dlqConf = std::unique_ptr<RdKafka::Conf>(
        RdKafka::Conf::create(RdKafka::Conf::CONF_GLOBAL));
    dlqConf->set("bootstrap.servers", brokers_, errstr);
    dlqProducer_.reset(RdKafka::Producer::create(dlqConf.get(), errstr));
    if (!dlqProducer_) {
        Logger::error("Failed to create DLQ producer", {{"error", errstr}});
    }
    
    Logger::info("Kafka consumer created", {
        {"brokers", brokers_},
        {"groupId", groupId_},
        {"autoOffsetReset", autoOffsetReset_}
    });
}

KafkaConsumer::~KafkaConsumer() {
    stop();
}

void KafkaConsumer::subscribe(const std::vector<std::string>& topics) {
    RdKafka::ErrorCode err = consumer_->subscribe(topics);
    if (err != RdKafka::ERR_NO_ERROR) {
        Logger::error("Failed to subscribe to topics", {{"error", RdKafka::err2str(err)}});
        throw std::runtime_error("Kafka subscribe failed");
    }
    Logger::info("Subscribed to Kafka topics", {{"topics", json(topics).dump()}});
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
    if (consumerThread_ && consumerThread_->joinable()) {
        consumerThread_->join();
    }
    if (consumer_) {
        consumer_->close();
    }
    if (dlqProducer_) {
        dlqProducer_->flush(5000);
    }
    Logger::info("Kafka consumer stopped");
}

void KafkaConsumer::consumeLoop() {
    Logger::info("Kafka consumer loop started");
    
    while (running_) {
        auto* msg = consumer_->consume(1000);
        if (!msg) continue;
        
        switch (msg->err()) {
            case RdKafka::ERR_NO_ERROR:
                handleMessage(*msg);
                break;
            case RdKafka::ERR__TIMED_OUT:
                break;
            case RdKafka::ERR__PARTITION_EOF:
                break;
            default:
                Logger::warn("Kafka consume error", {{"error", RdKafka::err2str(msg->err())}});
                break;
        }
        
        delete msg;
    }
}

void KafkaConsumer::handleMessage(RdKafka::Message& msg) {
    if (!msg.key() || !msg.payload()) return;
    
    try {
        auto payload = std::string(static_cast<const char*>(msg.payload()), msg.len());
        auto j = json::parse(payload);
        
        std::string eventType;
        if (j.contains("eventType")) {
            eventType = j["eventType"].get<std::string>();
        } else {
            eventType = *msg.key();
        }
        
        auto it = handlers_.find(eventType);
        if (it != handlers_.end()) {
            Logger::info("Processing Kafka event", {
                {"eventType", eventType},
                {"key", msg.key() ? *msg.key() : ""},
                {"topic", msg.topic_name()}
            });
            it->second(j);
        } else if (eventType.find("ticketflow.") == 0) {
            Logger::warn("No handler for event type", {{"eventType", eventType}});
        }
        
    } catch (const json::parse_error& e) {
        Logger::error("Failed to parse Kafka message", {
            {"error", e.what()},
            {"topic", msg.topic_name()}
        });
    } catch (const std::exception& e) {
        Logger::error("Error processing Kafka message", {
            {"error", e.what()},
            {"topic", msg.topic_name()}
        });
        handleDLQ(msg.topic_name(), {{"error", e.what()}});
    }
}

void KafkaConsumer::handleDLQ(const std::string& topic, const json& payload) {
    if (!dlqProducer_) return;
    
    std::string dlqTopic = topic + ".DLT";
    auto* drCb = static_cast<RdKafka::DeliveryReportCb*>(nullptr);
    
    auto message = payload.dump();
    RdKafka::ErrorCode err = dlqProducer_->produce(
        dlqTopic, RdKafka::Topic::PARTITION_UA,
        RdKafka::Producer::RK_MSG_COPY,
        const_cast<char*>(message.data()), message.size(),
        nullptr, 0, 0, drCb);
    
    if (err == RdKafka::ERR_NO_ERROR) {
        dlqProducer_->poll(0);
        Logger::info("Sent message to DLQ", {{"topic", dlqTopic}});
    } else {
        Logger::error("Failed to send to DLQ", {
            {"topic", dlqTopic},
            {"error", RdKafka::err2str(err)}
        });
    }
}
