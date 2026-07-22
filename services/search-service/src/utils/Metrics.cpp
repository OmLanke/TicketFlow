#include "Metrics.h"
#include "Logger.h"
#include <thread>

Metrics::Metrics()
    : registry_(std::make_shared<prometheus::Registry>()) {}

void Metrics::init(uint16_t port) {
    auto& inst = instance();

    auto& http_family = prometheus::BuildCounter()
        .Name("http_requests_total")
        .Help("Total HTTP requests")
        .Register(*inst.registry_);
    inst.httpRequestsTotal_ = &http_family.Add({});

    auto& http_dur = prometheus::BuildHistogram()
        .Name("http_request_duration_seconds")
        .Help("HTTP request duration in seconds")
        .Register(*inst.registry_);
    std::vector<double> httpBuckets{0.005, 0.01, 0.025, 0.05, 0.1, 0.25, 0.5, 1.0, 2.5, 5.0};
    inst.httpDurationSeconds_ = &http_dur.Add({}, httpBuckets);

    auto& search_family = prometheus::BuildCounter()
        .Name("search_queries_total")
        .Help("Total search queries by type")
        .Register(*inst.registry_);
    inst.searchQueriesTotal_ = &search_family.Add({{"type", "fulltext"}});

    auto& kafka_family = prometheus::BuildCounter()
        .Name("kafka_messages_total")
        .Help("Total Kafka messages consumed")
        .Register(*inst.registry_);
    inst.kafkaMessagesTotal_ = &kafka_family.Add({});

    auto& db_dur = prometheus::BuildHistogram()
        .Name("db_query_duration_seconds")
        .Help("DB query duration in seconds")
        .Register(*inst.registry_);
    std::vector<double> dbBuckets{0.001, 0.005, 0.01, 0.025, 0.05, 0.1, 0.25, 0.5, 1.0};
    inst.dbQueryDurationSeconds_ = &db_dur.Add({}, dbBuckets);

    auto& idx_size = prometheus::BuildGauge()
        .Name("search_index_size")
        .Help("Number of documents in search index")
        .Register(*inst.registry_);
    inst.indexSize_ = &idx_size.Add({});

    inst.exposer_ = std::make_unique<prometheus::Exposer>("0.0.0.0:" + std::to_string(port + 1), 1);
    inst.exposer_->RegisterCollectable(inst.registry_);

    Logger::info("Metrics initialized", {{"port", port + 1}});
}

Metrics& Metrics::instance() {
    static Metrics inst;
    return inst;
}

void Metrics::incrementHttpRequests(const std::string&, const std::string&, int) {
    httpRequestsTotal_->Increment();
}

void Metrics::observeHttpDuration(const std::string&, const std::string&, double seconds) {
    httpDurationSeconds_->Observe(seconds);
}

void Metrics::incrementSearchQueries(const std::string&) {
    searchQueriesTotal_->Increment();
}

void Metrics::incrementKafkaMessages(const std::string&, const std::string&) {
    kafkaMessagesTotal_->Increment();
}

void Metrics::observeDbQueryDuration(double seconds) {
    dbQueryDurationSeconds_->Observe(seconds);
}

void Metrics::setIndexSize(size_t size) {
    indexSize_->Set(static_cast<double>(size));
}
