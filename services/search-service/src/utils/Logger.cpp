#include "Logger.h"
#include <chrono>
#include <iomanip>
#include <sstream>

std::shared_ptr<spdlog::logger> Logger::logger_;
std::string Logger::serviceName_;

void Logger::init(const std::string& serviceName, const std::string& level) {
    serviceName_ = serviceName;
    logger_ = spdlog::stdout_color_mt(serviceName);
    
    spdlog::level::level_enum lvl = spdlog::level::info;
    if (level == "debug") lvl = spdlog::level::debug;
    else if (level == "warn") lvl = spdlog::level::warn;
    else if (level == "error") lvl = spdlog::level::err;
    
    logger_->set_level(lvl);
    logger_->set_pattern("[%Y-%m-%dT%H:%M:%S.%e%z] [%^%l%$] %v");
}

void Logger::log(spdlog::level::level_enum lvl, const std::string& message,
                 const json& context, const std::source_location& loc) {
    if (!logger_) return;

    json record;
    record["timestamp"] = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    record["service"] = serviceName_;
    record["message"] = message;
    record["file"] = std::string(loc.file_name());
    record["line"] = loc.line();
    record["function"] = std::string(loc.function_name());
    
    if (!context.empty()) {
        record["context"] = context;
    }

    logger_->log(lvl, record.dump());
}

void Logger::info(const std::string& message, const json& context, std::source_location loc) {
    log(spdlog::level::info, message, context, loc);
}

void Logger::warn(const std::string& message, const json& context, std::source_location loc) {
    log(spdlog::level::warn, message, context, loc);
}

void Logger::error(const std::string& message, const json& context, std::source_location loc) {
    log(spdlog::level::err, message, context, loc);
}

void Logger::debug(const std::string& message, const json& context, std::source_location loc) {
    log(spdlog::level::debug, message, context, loc);
}
