#include "HealthController.h"
#include <json/json.h>
#include <chrono>
#include <string>

void HealthController::health(const HttpRequestPtr& req,
                               std::function<void(const HttpResponsePtr&)>&& callback) {
    (void)req;
    auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    Json::Value resp;
    resp["status"] = "up";
    resp["service"] = "recommendation-service";
    resp["timestamp"] = std::to_string(now);
    auto httpResp = HttpResponse::newHttpJsonResponse(resp);
    httpResp->setStatusCode(k200OK);
    callback(httpResp);
}
