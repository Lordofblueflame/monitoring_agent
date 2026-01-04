#pragma once
#include <string>

struct HealthStatus {
    bool healthy;
    std::string message;
};

HealthStatus check_health() {
    return {
        true,
        "Service is healthy"
    };
}
