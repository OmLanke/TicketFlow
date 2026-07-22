#pragma once
#include <drogon/HttpController.h>
#include "../services/RecommendationService.h"
#include <memory>

using namespace drogon;

class RecommendationController : public drogon::HttpController<RecommendationController, false> {
public:
    explicit RecommendationController(std::shared_ptr<RecommendationService> service);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(RecommendationController::getRecommendations, "/api/recommendations", Get, Options);
    ADD_METHOD_TO(RecommendationController::getTrending, "/api/recommendations/trending", Get, Options);
    ADD_METHOD_TO(RecommendationController::getSimilar, "/api/recommendations/similar/{eventId}", Get, Options);
    METHOD_LIST_END

    void getRecommendations(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getTrending(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getSimilar(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback, const std::string& eventId);

private:
    std::shared_ptr<RecommendationService> service_;
    HttpResponsePtr makeError(const std::string& code, const std::string& message, HttpStatusCode status = k400BadRequest);
    HttpResponsePtr makeSuccess(const std::string& body);
    HttpResponsePtr makeOptions();
};
