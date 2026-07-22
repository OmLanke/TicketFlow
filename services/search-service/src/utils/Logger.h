#pragma once
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <nlohmann/json.hpp>
#include <memory>
#include <string>
#include <source_location>

using json = nlohmann::json;

class Logger {
public:
    static void init(const std::string& serviceName, const std::string& level = "info");

    static void info(const std::string& message, const json& context = json::object(),
                     std::source_location loc = std::source_location::current());
    static void warn(const std::string& message, const json& context = json::object(),
                     std::source_location loc = std::source_location::current());
    static void error(const std::string& message, const json& context = json::object(),
                      std::source_location loc = std::source_location::current());
    static void debug(const std::string& message, const json& context = json::object(),
                      std::source_location loc = std::source_location::current());

private:
    static std::shared_ptr<spdlog::logger> logger_;
    static std::string serviceName_;

    static void log(spdlog::level::level_enum lvl, const std::string& message,
                    const json& context, const std::source_location& loc);
};
