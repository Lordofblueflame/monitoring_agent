#pragma once

#include <thread>
#include <atomic>
#include <chrono>
#include <string>

#include <httplib.h>
#include <spdlog/spdlog.h>

#include "controllers/health_controller.hpp"
#include "controllers/metrics_controller.hpp"
#include <metrics.hpp>

#define DEFAULT_PORT 8080
#define DEFAULT_BIND_ADDR "0.0.0.0"
#define NONE_PORT 0

void start_http_server(Metrics& metrics, int port, const std::string& bind_address = DEFAULT_BIND_ADDR) {
    httplib::Server server;

    // register all routes 
    controllers::register_health_routes(server, metrics);
    controllers::register_metrics_routes(server, metrics);

    spdlog::info("Starting HTTP server on {}:{}", bind_address, port);

    while (true) {
        if (server.listen(bind_address.c_str(), port)) {
            spdlog::info("Server stopped gracefully.");
            break;
        }
        else {
            spdlog::error("Failed to bind to {}:{}. Retrying in 5s...", bind_address, port);
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }
}
