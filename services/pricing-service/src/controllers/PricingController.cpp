#include "PricingController.h"
#include "../utils/Logger.h"
#include "../utils/Metrics.h"
#include "../utils/Tracer.h"
#include <json/json.h>
#include <chrono>

PricingController::PricingController(std::shared_ptr<PricingService> service)
    : service_(std::move(service)) {}

HttpResponsePtr PricingController::makeError(const std::string& code, const std::string& message, HttpStatusCode status) {
    Json::Value error;
    error["error"]["code"] = code;
    error["error"]["message"] = message;
    auto resp = HttpResponse::newHttpJsonResponse(error);
    resp->setStatusCode(status);
    return resp;
}

HttpResponsePtr PricingController::makeSuccess(const std::string& body) {
    auto resp = HttpResponse::newHttpResponse();
    resp->setStatusCode(k200OK);
    resp->setContentTypeCode(CT_APPLICATION_JSON);
    resp->setBody(body);
    return resp;
}

HttpResponsePtr PricingController::makeOptions() {
    auto resp = HttpResponse::newHttpResponse();
    resp->setStatusCode(k204NoContent);
    resp->addHeader("Access-Control-Allow-Origin", "*");
    resp->addHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    resp->addHeader("Access-Control-Allow-Headers", "Content-Type, Authorization, x-user-id, x-user-email, x-user-role");
    return resp;
}

void PricingController::calculate(const HttpRequestPtr& req,
                                   std::function<void(const HttpResponsePtr&)>&& callback) {
    if (req->method() == Options) { callback(makeOptions()); return; }

    auto start = std::chrono::steady_clock::now();

    auto jsonPtr = req->getJsonObject();
    if (!jsonPtr) {
        callback(makeError("INVALID_JSON", "Request body must be valid JSON"));
        return;
    }

    auto j = nlohmann::json::parse(jsonPtr->toStyledString());
    auto priceRequest = PriceRequest::fromJson(j);

    if (priceRequest.eventId.empty()) {
        callback(makeError("MISSING_FIELD", "eventId is required"));
        return;
    }

    auto response = service_->calculatePrice(priceRequest);

    Metrics::instance().incrementHttpRequests("POST", "/api/pricing/calculate", 200);
    Metrics::instance().observeHttpDuration("POST", "/api/pricing/calculate",
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count());

    callback(makeSuccess(response.toJson().dump()));
}

void PricingController::preview(const HttpRequestPtr& req,
                                 std::function<void(const HttpResponsePtr&)>&& callback) {
    if (req->method() == Options) { callback(makeOptions()); return; }

    auto start = std::chrono::steady_clock::now();

    auto jsonPtr = req->getJsonObject();
    if (!jsonPtr) {
        callback(makeError("INVALID_JSON", "Request body must be valid JSON"));
        return;
    }

    auto j = nlohmann::json::parse(jsonPtr->toStyledString());
    auto priceRequest = PriceRequest::fromJson(j);

    auto response = service_->previewPrice(priceRequest);

    Metrics::instance().incrementHttpRequests("POST", "/api/pricing/preview", 200);
    Metrics::instance().observeHttpDuration("POST", "/api/pricing/preview",
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count());

    callback(makeSuccess(response.toJson().dump()));
}

void PricingController::getRules(const HttpRequestPtr& req,
                                  std::function<void(const HttpResponsePtr&)>&& callback) {
    if (req->method() == Options) { callback(makeOptions()); return; }

    auto start = std::chrono::steady_clock::now();

    auto rules = service_->getRules();

    nlohmann::json resp;
    resp["rules"] = nlohmann::json::array();
    for (const auto& rule : rules) {
        resp["rules"].push_back(rule.toJson());
    }
    resp["count"] = rules.size();

    Metrics::instance().incrementHttpRequests("GET", "/api/pricing/rules", 200);
    Metrics::instance().observeHttpDuration("GET", "/api/pricing/rules",
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count());

    callback(makeSuccess(resp.dump()));
}
