#include "SearchController.h"
#include "../utils/Logger.h"
#include "../utils/Metrics.h"
#include "../utils/Tracer.h"
#include <chrono>

SearchController::SearchController(std::shared_ptr<SearchService> searchService)
    : searchService_(std::move(searchService)) {}

HttpResponsePtr SearchController::makeError(const std::string& code, const std::string& message, HttpStatusCode status) {
    Json::Value error;
    error["error"]["code"] = code;
    error["error"]["message"] = message;
    auto resp = HttpResponse::newHttpJsonResponse(error);
    resp->setStatusCode(status);
    return resp;
}

HttpResponsePtr SearchController::makeSuccess(const std::string& body) {
    auto resp = HttpResponse::newHttpResponse();
    resp->setStatusCode(k200OK);
    resp->setContentTypeCode(CT_APPLICATION_JSON);
    resp->setBody(body);
    return resp;
}

HttpResponsePtr SearchController::makeOptions() {
    auto resp = HttpResponse::newHttpResponse();
    resp->setStatusCode(k204NoContent);
    resp->addHeader("Access-Control-Allow-Origin", "*");
    resp->addHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    resp->addHeader("Access-Control-Allow-Headers", "Content-Type, Authorization, x-user-id, x-user-email, x-user-role");
    return resp;
}

void SearchController::search(const HttpRequestPtr& req,
                               std::function<void(const HttpResponsePtr&)>&& callback) {
    if (req->method() == Options) {
        callback(makeOptions());
        return;
    }
    
    auto start = std::chrono::steady_clock::now();
    
    auto query = req->getOptionalParameter<std::string>("q");
    if (!query || query->empty()) {
        callback(makeError("MISSING_QUERY", "Query parameter 'q' is required"));
        return;
    }
    
    auto limit = req->getOptionalParameter<int>("limit").value_or(20);
    auto offset = req->getOptionalParameter<int>("offset").value_or(0);
    
    if (limit > 100) limit = 100;
    
    auto results = searchService_->search(*query, static_cast<size_t>(limit), static_cast<size_t>(offset));
    
    Metrics::instance().observeHttpDuration("GET", "/api/search",
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count());
    Metrics::instance().incrementHttpRequests("GET", "/api/search", 200);
    
    callback(makeSuccess(results.toJson().dump()));
}

void SearchController::autocomplete(const HttpRequestPtr& req,
                                     std::function<void(const HttpResponsePtr&)>&& callback) {
    if (req->method() == Options) {
        callback(makeOptions());
        return;
    }
    
    auto start = std::chrono::steady_clock::now();
    
    auto query = req->getOptionalParameter<std::string>("q");
    if (!query || query->empty()) {
        callback(makeError("MISSING_QUERY", "Query parameter 'q' is required"));
        return;
    }
    
    auto limit = req->getOptionalParameter<int>("limit").value_or(10);
    if (limit > 50) limit = 50;
    
    auto suggestions = searchService_->autocomplete(*query, static_cast<size_t>(limit));
    
    nlohmann::json resp;
    resp["prefix"] = *query;
    resp["suggestions"] = suggestions;
    
    Metrics::instance().observeHttpDuration("GET", "/api/search/autocomplete",
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count());
    Metrics::instance().incrementHttpRequests("GET", "/api/search/autocomplete", 200);
    
    callback(makeSuccess(resp.dump()));
}

void SearchController::trending(const HttpRequestPtr& req,
                                 std::function<void(const HttpResponsePtr&)>&& callback) {
    if (req->method() == Options) {
        callback(makeOptions());
        return;
    }
    
    auto start = std::chrono::steady_clock::now();
    
    auto limit = req->getOptionalParameter<int>("limit").value_or(10);
    if (limit > 50) limit = 50;
    
    auto queries = searchService_->trending(static_cast<size_t>(limit));
    
    nlohmann::json resp;
    resp["trending"] = queries;
    resp["limit"] = limit;
    
    Metrics::instance().observeHttpDuration("GET", "/api/search/trending",
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count());
    Metrics::instance().incrementHttpRequests("GET", "/api/search/trending", 200);
    
    callback(makeSuccess(resp.dump()));
}
