#pragma once
#include <drogon/HttpController.h>
#include <memory>

using namespace drogon;

class HealthController : public drogon::HttpController<HealthController, false> {
public:
    HealthController() = default;

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(HealthController::health, "/health", Get);
    METHOD_LIST_END

    void health(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);

private:
    HttpResponsePtr makeHealthResponse();
};
