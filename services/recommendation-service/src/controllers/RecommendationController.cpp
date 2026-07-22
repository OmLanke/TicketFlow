#include "RecommendationController.h"
#include "../utils/Logger.h"
#include "../utils/Metrics.h"
#include "../utils/Tracer.h"
#include <json/json.h>
#include <chrono>

RecommendationController::RecommendationController(std::shared_ptr<RecommendationService> service)
    : service_(std::move(service)) {}

HttpResponsePtr RecommendationController::makeError(const std::string& code, const std::string& message, HttpStatusCode status) {
    Json::Value error;
    error["error"]["code"] = code;
    error["error"]["message"] = message;
    auto resp = HttpResponse::newHttpJsonResponse(error);
    resp->setStatusCode(status);
    return resp;
}

HttpResponsePtr RecommendationController::makeSuccess(const std::string& body) {
    auto resp = HttpResponse::newHttpResponse();
    resp->setStatusCode(k200OK);
    resp->setContentTypeCode(CT_APPLICATION_JSON);
    resp->setBody(body);
    return resp;
}

HttpResponsePtr RecommendationController::makeOptions() {
    auto resp = HttpResponse::newHttpResponse();
    resp->setStatusCode(k204NoContent);
    resp->addHeader("Access-Control-Allow-Origin", "*");
    resp->addHeader("Access-Control-Allow-Methods", "GET, OPTIONS");
    resp->addHeader("Access-Control-Allow-Headers", "Content-Type, Authorization, x-user-id, x-user-email, x-user-role");
    return resp;
}

void RecommendationController::getRecommendations(
    const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (req->method() == Options) { callback(makeOptions()); return; }

    auto start = std::chrono::steady_clock::now();

    auto userId = req->getHeader("x-user-id");
    if (userId.empty()) {
        callback(makeError("MISSING_USER_ID", "x-user-id header is required for personalized recommendations"));
        return;
    }

    auto limit = req->getOptionalParameter<int>("limit").value_or(20);
    if (limit > 100) limit = 100;

    auto recommendations = service_->getPersonalizedRecommendations(userId, static_cast<size_t>(limit));

    Metrics::instance().incrementHttpRequests("GET", "/api/recommendations", 200);
    Metrics::instance().observeHttpDuration("GET", "/api/recommendations",
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count());

    callback(makeSuccess(recommendations.toJson().dump()));
}

void RecommendationController::getTrending(
    const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    if (req->method() == Options) { callback(makeOptions()); return; }

    auto start = std::chrono::steady_clock::now();

    auto limit = req->getOptionalParameter<int>("limit").value_or(20);
    if (limit > 100) limit = 100;

    auto recommendations = service_->getTrendingRecommendations(static_cast<size_t>(limit));

    Metrics::instance().incrementHttpRequests("GET", "/api/recommendations/trending", 200);
    Metrics::instance().observeHttpDuration("GET", "/api/recommendations/trending",
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count());

    callback(makeSuccess(recommendations.toJson().dump()));
}

void RecommendationController::getSimilar(
    const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback,
    const std::string& eventId) {
    if (req->method() == Options) { callback(makeOptions()); return; }

    auto start = std::chrono::steady_clock::now();

    if (eventId.empty()) {
        callback(makeError("MISSING_EVENT_ID", "eventId path parameter is required"));
        return;
    }

    auto limit = req->getOptionalParameter<int>("limit").value_or(10);
    if (limit > 50) limit = 50;

    auto recommendations = service_->getSimilarEvents(eventId, static_cast<size_t>(limit));

    Metrics::instance().incrementHttpRequests("GET", "/api/recommendations/similar", 200);
    Metrics::instance().observeHttpDuration("GET", "/api/recommendations/similar",
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count());

    callback(makeSuccess(recommendations.toJson().dump()));
}
