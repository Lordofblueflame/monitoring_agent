#pragma once

#include <thread>
#include <chrono>
#include <string>

#include <httplib.h>
#include <spdlog/spdlog.h>

#include "controllers/health_controller.hpp"
#include "controllers/metrics_controller.hpp"
#include "metrics.hpp"

namespace monitoring {

// Prefer constexpr over macros for configuration defaults
inline constexpr int DEFAULT_PORT = 8080;
inline constexpr const char* DEFAULT_BIND_ADDR = "0.0.0.0";
inline constexpr int NONE_PORT = 0;

// Start_Http_Server: bind_address default is "0.0.0.0" which is required for containers.
inline void Start_Http_Server(Metrics& metrics, int port, const std::string& bind_address = DEFAULT_BIND_ADDR) {
    httplib::Server server;

    // Register all routes
    controllers::register_health_routes(server, metrics);
    controllers::register_metrics_routes(server, metrics);

    spdlog::info("Starting HTTP server on {}:{}", bind_address, port);

    while (true) {
        if (server.listen(bind_address.c_str(), port)) {
            spdlog::info("Server stopped gracefully.");
            break;
        } else {
            spdlog::error("Failed to bind to {}:{}. Retrying in 5s...", bind_address, port);
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }
}

} // namespace monitoring
