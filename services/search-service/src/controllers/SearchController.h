#pragma once
#include <drogon/HttpController.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <drogon/utils/Utilities.h>
#include "../services/SearchService.h"
#include <memory>

using namespace drogon;

class SearchController : public drogon::HttpController<SearchController, false> {
public:
    explicit SearchController(std::shared_ptr<SearchService> searchService);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(SearchController::search, "/api/search", Get, Options);
    ADD_METHOD_TO(SearchController::autocomplete, "/api/search/autocomplete", Get, Options);
    ADD_METHOD_TO(SearchController::trending, "/api/search/trending", Get, Options);
    METHOD_LIST_END

    void search(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void autocomplete(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void trending(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<SearchService> searchService_;
    
    HttpResponsePtr makeError(const std::string& code, const std::string& message, HttpStatusCode status = k400BadRequest);
    HttpResponsePtr makeSuccess(const std::string& body);
    HttpResponsePtr makeOptions();
};
