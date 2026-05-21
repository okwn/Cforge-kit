/**
 * @file handlers.cpp
 * @brief HTTP request handler implementations.
 */

#include "handlers.hpp"

#include <sstream>

#include "logger.hpp"

namespace {

// Helper to build JSON object response
std::string json_object(std::initializer_list<std::pair<const char*, std::string>> fields) {
    std::ostringstream oss;
    oss << "{";
    bool first = true;
    for (const auto& [key, value] : fields) {
        if (!first) oss << ",";
        first = false;
        oss << "\"" << key << "\":\"" << value << "\"";
    }
    oss << "}";
    return oss.str();
}

}  // namespace

void register_handlers(server::Server& srv) {
    srv.register_handler(server::HttpMethod::Get, "/health", &handlers::health_check);
    srv.register_handler(server::HttpMethod::Get, "/api/info", &handlers::get_info);
    srv.register_handler(server::HttpMethod::Post, "/api/echo", &handlers::echo);

    logger::info("Registered {} handlers", 3);
}

namespace handlers {

server::Response health_check(const server::Request&) {
    return server::Response::ok(R"({"status":"healthy"})");
}

server::Response get_info(const server::Request&) {
    return server::Response::ok(json_object({
        {"service", "myService"},
        {"version", "1.0.0"},
        {"status", "running"}
    }));
}

server::Response echo(const server::Request& req) {
    // Simple JSON passthrough - just wrap the body
    if (req.body.empty()) {
        return server::Response::bad_request(R"({"error":"empty body"})");
    }
    return server::Response::ok(req.body);
}

}  // namespace handlers