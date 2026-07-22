#pragma once
#include <string>
#include <memory>
#include <chrono>

class Tracer {
public:
    static void init(const std::string& serviceName, const std::string& endpoint = "") {
        (void)serviceName; (void)endpoint;
    }

    class Span {
    public:
        Span() = default;
        ~Span() = default;
        Span(Span&&) = default;
        Span& operator=(Span&&) = default;
        void setAttribute(const std::string&, const std::string&) {}
    };
};
