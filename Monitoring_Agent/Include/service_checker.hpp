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

struct IServiceChecker {
    virtual ~IServiceChecker() = default;
    virtual bool check_once() = 0;
    virtual std::string name() const = 0;
};

class TcpChecker : public IServiceChecker {
public:
    TcpChecker(std::string host, int port)
        : host_(std::move(host)), port_(port) {}

    bool check_once() override {
        if (port_ <= NONE_PORT) {
            spdlog::error("TcpChecker {} - no port configured (port==0). Provide port via env/args/config.", host_);
            return false;
        }

        addrinfo hints{};
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;
        std::string port_str = std::to_string(port_);

        addrinfo* res = nullptr;
        int gai = getaddrinfo(host_.c_str(), port_str.c_str(), &hints, &res);
        if (gai != NULL) {
            spdlog::error("TcpChecker {}:{} - getaddrinfo(): {}", host_, port_, gai == EAI_SYSTEM ? std::strerror(errno) : gai_strerror(gai));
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
                spdlog::info("TcpChecker {}:{} reachable", host_, port_);
                return true;
            } else {
                last_errno = errno;
                ::close(sock);
            }
        }

        freeaddrinfo(res);
        spdlog::warn("TcpChecker {}:{} not reachable: {}", host_, port_, std::strerror(last_errno));
        return false;
    }

    std::string name() const override {
        return "tcp://" + host_ + ":" + std::to_string(port_);
    }

private:
    std::string host_;
    int port_;
};

class CheckerRunner {
public:
    CheckerRunner(std::unique_ptr<IServiceChecker> checker,
                  Metrics& metrics,
                  int interval_seconds)
        : checker_(std::move(checker)),
          metrics_(metrics),
          interval_seconds_(interval_seconds),
          running_(false) {}

    ~CheckerRunner() {
        stop();
    }

    void start() {
        bool expected = false;
        if (!running_.compare_exchange_strong(expected, true)) return;

        thread_ = std::thread([this]() {
            while (running_.load()) {
                bool ok = false;
                try {
                    ok = checker_->check_once();
                } catch (const std::exception& ex) {
                    spdlog::error("Checker '{}' threw exception: {}", checker_->name(), ex.what());
                    ok = false;
                } catch (...) {
                    spdlog::error("Checker '{}' threw unknown exception", checker_->name());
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

    void stop() {
        bool expected = true;
        if (!running_.compare_exchange_strong(expected, false)) {
            // not running
            return;
        }
        cv_.notify_all();
        if (thread_.joinable()) thread_.join();
    }

private:
    std::unique_ptr<IServiceChecker> checker_;
    Metrics& metrics_;
    int interval_seconds_;
    std::atomic<bool> running_;
    std::thread thread_;
    std::mutex mutex_;
    std::condition_variable cv_;
};

inline std::unique_ptr<IServiceChecker> make_checker(const std::string& type,
                                                     const std::string& host,
                                                     int port = NONE_PORT) {
    if (type == "tcp") {
        return std::make_unique<TcpChecker>(host, port);
    }
    if (type == "postgres" || type == "postgresql" || type == "pg") {
        spdlog::info("make_checker: 'postgres' requested. Expected port is 5432 (documentation only). "
                     "Provide explicit port to avoid relying on defaults.");
        return std::make_unique<TcpChecker>(host, port);
    }
    if (type == "mysql") {
        spdlog::info("make_checker: 'mysql' requested. Expected port is 3306 (documentation only). "
                     "Provide explicit port to avoid relying on defaults.");
        return std::make_unique<TcpChecker>(host, port);
    }

    spdlog::warn("make_checker: unknown type '{}', creating generic tcp checker. Provide explicit port.", type);
    return std::make_unique<TcpChecker>(host, port);
}

inline std::shared_ptr<CheckerRunner> start_checker_detached(const std::string& type,
                                                            Metrics& metrics,
                                                            const std::string& host,
                                                            int port = NONE_PORT,
                                                            int interval_seconds = 10) {
    auto checker = make_checker(type, host, port);
    auto runner = std::make_shared<CheckerRunner>(std::move(checker), metrics, interval_seconds);
    runner->start();
    return runner;
}

inline void start_service_checker(Metrics& metrics,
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
                }
                else {
                    metrics.failed_service_checks++;
                    spdlog::warn("Service {}:{} returned {}", host, port, res->status);
                }
            }
            else {
                metrics.failed_service_checks++;
                spdlog::error("Failed to connect to service {}:{}", host, port);
            }

            std::this_thread::sleep_for(std::chrono::seconds(interval_seconds));
        }
    }).detach();
}

inline void start_postgres_checker(Metrics& metrics,
                                   const std::string& host,
                                   int port = NONE_PORT,
                                   int interval_seconds = 10) {
    (void)start_checker_detached("postgres", metrics, host, port, interval_seconds);
}

} // namespace monitoring
