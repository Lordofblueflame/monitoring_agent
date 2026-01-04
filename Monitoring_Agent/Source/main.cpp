#include <cstdlib>
#include <string>
#include <memory>
#include <vector>

#include <spdlog/spdlog.h>

#include "http_server.hpp"
#include "service_checker.hpp"
#include "metrics.hpp"

int main() {
    // Read configuration from environment variables
    const char* port_env = std::getenv("PORT");
    int port = port_env ? std::atoi(port_env) : monitoring::DEFAULT_PORT;
    if (!port_env) {
        spdlog::warn("ENV PORT not set - using default {}. Consider setting PORT via environment or config.", port);
    }

    const char* bind_env = std::getenv("BIND_ADDR");
    std::string bind_addr = bind_env ? bind_env : monitoring::DEFAULT_BIND_ADDR;
    if (!bind_env) {
        spdlog::info("ENV BIND_ADDR not set - using default '{}'.", bind_addr);
    }

    const char* target_host_env = std::getenv("TARGET_HOST");
    const char* target_port_env = std::getenv("TARGET_PORT");
    const char* target_type_env = std::getenv("TARGET_TYPE");
    const char* interval_env = std::getenv("CHECK_INTERVAL");

    std::string target_type = target_type_env ? target_type_env : std::string("tcp");
    int service_port = target_port_env ? std::atoi(target_port_env) : monitoring::NONE_PORT;
    int interval_seconds = interval_env ? std::atoi(interval_env) : 10;

    Metrics metrics;

    std::vector<std::shared_ptr<monitoring::Checker_Runner>> runners;

    auto tcp_checker = std::make_unique<monitoring::Tcp_Checker>(target_host_env, service_port);
    auto runner = monitoring::Start_Checker_Detached(std::move(tcp_checker), metrics, interval_seconds);
    runners.push_back(runner);

    monitoring::Start_Http_Server(metrics, port, bind_addr);

    // On server exit, stop checker if running
    for (auto& runner : runners) {
        runner->Stop();
    }

    return 0;
}
