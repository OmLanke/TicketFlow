#pragma once
#include <drogon/HttpController.h>
#include "../services/PricingService.h"
#include <memory>

using namespace drogon;

class PricingController : public drogon::HttpController<PricingController, false> {
public:
    explicit PricingController(std::shared_ptr<PricingService> service);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(PricingController::calculate, "/api/pricing/calculate", Post, Options);
    ADD_METHOD_TO(PricingController::preview, "/api/pricing/preview", Post, Options);
    ADD_METHOD_TO(PricingController::getRules, "/api/pricing/rules", Get, Options);
    METHOD_LIST_END

    void calculate(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void preview(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void getRules(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<PricingService> service_;
    HttpResponsePtr makeError(const std::string& code, const std::string& message, HttpStatusCode status = k400BadRequest);
    HttpResponsePtr makeSuccess(const std::string& body);
    HttpResponsePtr makeOptions();
};
