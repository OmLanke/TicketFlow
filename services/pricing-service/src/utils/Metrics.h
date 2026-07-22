#pragma once
#include <prometheus/counter.h>
#include <prometheus/histogram.h>
#include <prometheus/gauge.h>
#include <prometheus/registry.h>
#include <prometheus/exposer.h>
#include <memory>
#include <string>

class Metrics {
public:
    static void init(uint16_t port);
    static Metrics& instance();

    void incrementHttpRequests(const std::string& method, const std::string& path, int status);
    void observeHttpDuration(const std::string& method, const std::string& path, double seconds);
    void incrementPricingCalculations(const std::string& seatType);
    void incrementKafkaMessages(const std::string& topic, const std::string& status);
    void observeDbQueryDuration(double seconds);

private:
    Metrics();
    std::shared_ptr<prometheus::Registry> registry_;
    std::unique_ptr<prometheus::Exposer> exposer_;
    prometheus::Counter* httpRequestsTotal_;
    prometheus::Histogram* httpDurationSeconds_;
    prometheus::Counter* pricingCalculationsTotal_;
    prometheus::Counter* kafkaMessagesTotal_;
    prometheus::Histogram* dbQueryDurationSeconds_;
};
