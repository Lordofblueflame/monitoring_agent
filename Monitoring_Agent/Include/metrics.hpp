#pragma once
#include <atomic>
#include <chrono>

struct Metrics {
    std::atomic<int> request_count{ 0 };
    std::atomic<int> error_count{ 0 };
    std::atomic<int> failed_service_checks{ 0 };
    std::atomic<int> successful_service_checks{ 0 };

    std::chrono::steady_clock::time_point start_time{ std::chrono::steady_clock::now() };

    long uptime_seconds() const {
        auto now = std::chrono::steady_clock::now();
        return std::chrono::duration_cast<std::chrono::seconds>(now - start_time).count();
    }
};