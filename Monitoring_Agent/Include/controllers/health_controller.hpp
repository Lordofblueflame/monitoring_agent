#pragma once
#include <httplib.h>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

#include "metrics.hpp"
#include "health.hpp"


namespace controllers {

    inline void register_health_routes(httplib::Server& server, Metrics& metrics) {
        server.Get("/health", [&](const httplib::Request&, httplib::Response& res) {
            auto health = check_health();

            nlohmann::json response = {
                {"status", health.healthy ? "UP" : "DOWN"},
                {"message", health.message}
            };

            res.set_content(response.dump(), "application/json");
            res.status = health.healthy ? 200 : 503;

            metrics.request_count++;
            spdlog::info("GET /health -> {}", health.healthy ? "UP" : "DOWN");
            });
    }

} 
