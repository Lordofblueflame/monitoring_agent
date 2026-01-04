#pragma once

#include "http_server.hpp"
#include <httplib.h>
#include <spdlog/spdlog.h>
#include <thread>
#include <chrono>
#include <memory>
#include <atomic>
#include <string>
#include <condition_variable>
#include <mutex>

#if defined(__unix__) || defined(__APPLE__)
#  include <sys/socket.h>
#  include <arpa/inet.h>
#  include <netinet/in.h>
#  include <unistd.h>
#  include <errno.h>
#  include <cstring>
#  include <netdb.h>
#endif

namespace monitoring {

// Interface for service checkers
struct IService_Checker {
    virtual ~IService_Checker() = default;
    virtual bool Check_Once() = 0;
    virtual std::string Name() const = 0;
};

// TCP-based checker (resolves names and attempts connect)
class Tcp_Checker : public IService_Checker {
public:
    Tcp_Checker(std::string host, int port)
        : host_(std::move(host)), port_(port) {}

    bool Check_Once() override {
        if (port_ <= NONE_PORT) {
            spdlog::error("Tcp_Checker {} - no port configured (port==0). Provide port via env/args/config.", host_);
            return false;
        }

        addrinfo hints{};
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;
        std::string port_str = std::to_string(port_);

        addrinfo* res = nullptr;
        int gai = getaddrinfo(host_.c_str(), port_str.c_str(), &hints, &res);
        if (gai != 0) {
            spdlog::error("Tcp_Checker {}:{} - getaddrinfo(): {}", host_, port_, gai == EAI_SYSTEM ? std::strerror(errno) : gai_strerror(gai));
            return false;
        }

        int last_errno = 0;
        for (addrinfo* p = res; p != nullptr; p = p->ai_next) {
            int sock = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
            if (sock < 0) {
                last_errno = errno;
                continue;
            }

            if (connect(sock, p->ai_addr, static_cast<int>(p->ai_addrlen)) == 0) {
                ::close(sock);
                freeaddrinfo(res);
                spdlog::info("Tcp_Checker {}:{} reachable", host_, port_);
                return true;
            } else {
                last_errno = errno;
                ::close(sock);
            }
        }

        freeaddrinfo(res);
        spdlog::warn("Tcp_Checker {}:{} not reachable: {}", host_, port_, std::strerror(last_errno));
        return false;
    }

    std::string Name() const override {
        return "tcp://" + host_ + ":" + std::to_string(port_);
    }

private:
    std::string host_;
    int port_;
};

// Runner that periodically invokes a checker in a background thread.
class Checker_Runner {
public:
    Checker_Runner(std::unique_ptr<IService_Checker> checker,
                   Metrics& metrics,
                   int interval_seconds)
        : checker_(std::move(checker)),
          metrics_(metrics),
          interval_seconds_(interval_seconds),
          running_(false) {}

    ~Checker_Runner() {
        Stop();
    }

    // Start background thread. Caller should hold shared_ptr to keep runner alive.
    void Start() {
        bool expected = false;
        if (!running_.compare_exchange_strong(expected, true)) return;

        thread_ = std::thread([this]() {
            while (running_.load()) {
                bool ok = false;
                try {
                    ok = checker_->Check_Once();
                } catch (const std::exception& ex) {
                    spdlog::error("Checker '{}' threw exception: {}", checker_->Name(), ex.what());
                    ok = false;
                } catch (...) {
                    spdlog::error("Checker '{}' threw unknown exception", checker_->Name());
                    ok = false;
                }

                if (ok) metrics_.successful_service_checks++;
                else metrics_.failed_service_checks++;

                std::unique_lock<std::mutex> lk(mutex_);
                cv_.wait_for(lk, std::chrono::seconds(interval_seconds_), [this]() {
                    return !running_.load();
                });
            }
        });
    }

    // Stop and join thread
    void Stop() {
        bool expected = true;
        if (!running_.compare_exchange_strong(expected, false)) {
            return;
        }
        cv_.notify_all();
        if (thread_.joinable()) thread_.join();
    }

private:
    std::unique_ptr<IService_Checker> checker_;
    Metrics& metrics_;
    int interval_seconds_;
    std::atomic<bool> running_;
    std::thread thread_;
    std::mutex mutex_;
    std::condition_variable cv_;
};

// Start checker and detach (now accepts a constructed checker)
inline std::shared_ptr<Checker_Runner> Start_Checker_Detached(std::unique_ptr<IService_Checker> checker,
                                                              Metrics& metrics,
                                                              int interval_seconds = 10) {
    auto runner = std::make_shared<Checker_Runner>(std::move(checker), metrics, interval_seconds);
    runner->Start();
    return runner;
}

// Lightweight HTTP wrapper for legacy checks (kept for backward compatibility)
inline void Start_Service_Checker(Metrics& metrics,
                                  const std::string& host,
                                  int port,
                                  const std::string& endpoint = "/health",
                                  int interval_seconds = 10) {
    std::thread([host, port, endpoint, interval_seconds, &metrics]() {
        httplib::Client client(host.c_str(), port);

        while (true) {
            if (auto res = client.Get(endpoint.c_str())) {
                if (res->status == 200) {
                    metrics.successful_service_checks++;
                    spdlog::info("Service {}:{} is UP", host, port);
                } else {
                    metrics.failed_service_checks++;
                    spdlog::warn("Service {}:{} returned {}", host, port, res->status);
                }
            } else {
                metrics.failed_service_checks++;
                spdlog::error("Failed to connect to service {}:{}", host, port);
            }

            std::this_thread::sleep_for(std::chrono::seconds(interval_seconds));
        }
    }).detach();
}

} // namespace monitoring
