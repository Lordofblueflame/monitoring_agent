#include <iostream>
#include <cstdlib>
#include <string>
#include <memory>

#include <spdlog/spdlog.h>

#include "http_server.hpp"
#include "service_checker.hpp"
#include "metrics.hpp"

int main() {
    const char* port_env = std::getenv("PORT");
    int port = port_env ? std::atoi(port_env) : DEFAULT_PORT;
    if (!port_env) {
        spdlog::warn("ENV PORT not set — using default {}. Consider setting PORT via environment or config.", port);
    }

    const char* bind_env = std::getenv("BIND_ADDR");
    std::string bind_addr = bind_env ? bind_env : DEFAULT_BIND_ADDR;
    if (!bind_env) {
        spdlog::info("ENV BIND_ADDR not set — using default '{}'.", bind_addr);
    }

    const char* target_host_env = std::getenv("TARGET_HOST");
    const char* target_port_env = std::getenv("TARGET_PORT");
    const char* target_type_env = std::getenv("TARGET_TYPE");
    const char* interval_env = std::getenv("CHECK_INTERVAL");

    std::string target_type = target_type_env ? target_type_env : "tcp";
    int service_port = target_port_env ? std::atoi(target_port_env) : 0;
    int interval_seconds = interval_env ? std::atoi(interval_env) : 10;

    Metrics metrics;

    std::shared_ptr<monitoring::CheckerRunner> checker_runner;
    if (target_host_env) {
        spdlog::info("Starting service checker: type='{}' host='{}' port='{}' interval='{}s'",
                     target_type, target_host_env, service_port, interval_seconds);

        checker_runner = monitoring::start_checker_detached(target_type, metrics, target_host_env, service_port, interval_seconds);
    } else {
        spdlog::info("No TARGET_HOST provided — not starting any service checker.");
    }

    start_http_server(metrics, port, bind_addr);

    if (checker_runner) {
        checker_runner->stop();
    }

    return 0;
}
