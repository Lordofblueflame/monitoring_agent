#pragma once
#include <httplib.h>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

#include "metrics.hpp"


namespace controllers {

    inline void register_metrics_routes(httplib::Server& server, Metrics& metrics) {
        server.Get("/metrics", [&](const httplib::Request&, httplib::Response& res) {
            nlohmann::json response = {
                {"requests_total", metrics.request_count.load()},
                {"errors_total", metrics.error_count.load()},
                {"uptime_seconds", metrics.uptime_seconds()},
                {"successful_service_checks", metrics.successful_service_checks.load()},
                {"failed_service_checks", metrics.failed_service_checks.load()}
            };

            res.set_content(response.dump(), "application/json");
            res.status = 200;
            metrics.request_count++;
            });
    }

}
