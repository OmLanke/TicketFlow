#include "KafkaProducer.h"
#include "../utils/Logger.h"
#include <chrono>

KafkaProducer::KafkaProducer(const std::string& brokers) {
    auto conf = std::unique_ptr<RdKafka::Conf>(RdKafka::Conf::create(RdKafka::Conf::CONF_GLOBAL));
    std::string errstr;
    conf->set("bootstrap.servers", brokers, errstr);
    conf->set("message.timeout.ms", "5000", errstr);
    producer_.reset(RdKafka::Producer::create(conf.get(), errstr));
    if (!producer_) throw std::runtime_error("Producer creation failed: " + errstr);
}

KafkaProducer::~KafkaProducer() { if (producer_) producer_->flush(5000); }

bool KafkaProducer::send(const std::string& topic, const std::string& key, const json& payload) {
    auto message = payload.dump();
    auto err = producer_->produce(topic, RdKafka::Topic::PARTITION_UA,
        RdKafka::Producer::RK_MSG_COPY, const_cast<char*>(message.data()), message.size(),
        key.c_str(), key.size(), 0, nullptr);
    if (err == RdKafka::ERR_NO_ERROR) { producer_->poll(0); return true; }
    Logger::error("Produce failed", {{"topic", topic}, {"error", RdKafka::err2str(err)}});
    return false;
}

bool KafkaProducer::sendEvent(const std::string& eventType, const json& data) {
    json envelope = data;
    envelope["eventType"] = eventType;
    envelope["timestamp"] = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    return send(eventType, eventType, envelope);
}

void KafkaProducer::flush(int timeoutMs) { if (producer_) producer_->flush(timeoutMs); }
