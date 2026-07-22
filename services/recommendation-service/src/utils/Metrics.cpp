#include "Metrics.h"
#include "Logger.h"

Metrics::Metrics() : registry_(std::make_shared<prometheus::Registry>()) {}

void Metrics::init(uint16_t port) {
    auto& inst = instance();

    auto& http_fam = prometheus::BuildCounter().Name("http_requests_total").Help("Total HTTP requests").Register(*inst.registry_);
    inst.httpRequestsTotal_ = &http_fam.Add({});
    auto& http_dur = prometheus::BuildHistogram().Name("http_request_duration_seconds").Help("HTTP request duration").Register(*inst.registry_);
    inst.httpDurationSeconds_ = &http_dur.Add({}, std::vector<double>{0.005, 0.01, 0.025, 0.05, 0.1, 0.25, 0.5, 1.0, 2.5, 5.0});
    auto& rec_fam = prometheus::BuildCounter().Name("recommendations_total").Help("Recommendations served by type").Register(*inst.registry_);
    inst.recommendationsTotal_ = &rec_fam.Add({{"type", "personalized"}});
    auto& kafka_fam = prometheus::BuildCounter().Name("kafka_messages_total").Help("Kafka messages").Register(*inst.registry_);
    inst.kafkaMessagesTotal_ = &kafka_fam.Add({});
    auto& db_dur = prometheus::BuildHistogram().Name("db_query_duration_seconds").Help("DB query duration").Register(*inst.registry_);
    inst.dbQueryDurationSeconds_ = &db_dur.Add({}, std::vector<double>{0.001, 0.005, 0.01, 0.025, 0.05, 0.1, 0.25, 0.5, 1.0});
    inst.cacheHitsTotal_ = &prometheus::BuildCounter().Name("cache_hits_total").Help("Cache hits").Register(*inst.registry_).Add({});
    inst.cacheMissesTotal_ = &prometheus::BuildCounter().Name("cache_misses_total").Help("Cache misses").Register(*inst.registry_).Add({});

    inst.exposer_ = std::make_unique<prometheus::Exposer>("0.0.0.0:" + std::to_string(port + 1), 1);
    inst.exposer_->RegisterCollectable(inst.registry_);
    Logger::info("Metrics initialized", {{"port", port + 1}});
}

Metrics& Metrics::instance() { static Metrics inst; return inst; }
void Metrics::incrementHttpRequests(const std::string&, const std::string&, int) { httpRequestsTotal_->Increment(); }
void Metrics::observeHttpDuration(const std::string&, const std::string&, double s) { httpDurationSeconds_->Observe(s); }
void Metrics::incrementRecommendations(const std::string&) { recommendationsTotal_->Increment(); }
void Metrics::incrementKafkaMessages(const std::string&, const std::string&) { kafkaMessagesTotal_->Increment(); }
void Metrics::observeDbQueryDuration(double s) { dbQueryDurationSeconds_->Observe(s); }
void Metrics::setCacheHit(bool hit) { if (hit) cacheHitsTotal_->Increment(); else cacheMissesTotal_->Increment(); }
