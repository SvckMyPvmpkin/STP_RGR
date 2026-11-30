#pragma once

#include "domain/EndpointStatus.hpp"

#include <chrono>
#include <optional>
#include <string>

namespace domain {

struct CheckTransition {
    bool incidentOpened = false;
    bool incidentResolved = false;
};

class Endpoint {
public:
    using TimePoint = std::chrono::system_clock::time_point;

    Endpoint(std::string name,
             std::string host,
             int port,
             int intervalSec = 10,
             int failureThreshold = 3,
             bool enabled = true);

    static Endpoint restore(int id,
                            std::string name,
                            std::string host,
                            int port,
                            int intervalSec,
                            int failureThreshold,
                            EndpointStatus status,
                            int consecutiveFailures,
                            bool enabled,
                            std::optional<int> lastLatencyMs,
                            std::optional<TimePoint> lastCheckedAt);

    CheckTransition applyCheckResult(bool success,
                                     int latencyMs,
                                     TimePoint checkedAt = std::chrono::system_clock::now());

    void updateSettings(std::string name,
                        std::string host,
                        int port,
                        int intervalSec,
                        int failureThreshold);

    void pause();
    void resume();
    void assignId(int id);

    int id() const noexcept { return id_; }
    const std::string& name() const noexcept { return name_; }
    const std::string& host() const noexcept { return host_; }
    int port() const noexcept { return port_; }
    int intervalSec() const noexcept { return intervalSec_; }
    int failureThreshold() const noexcept { return failureThreshold_; }
    EndpointStatus status() const noexcept { return status_; }
    int consecutiveFailures() const noexcept { return consecutiveFailures_; }
    bool isEnabled() const noexcept { return enabled_; }
    std::optional<int> lastLatencyMs() const noexcept { return lastLatencyMs_; }
    std::optional<TimePoint> lastCheckedAt() const noexcept { return lastCheckedAt_; }

private:
    Endpoint(int id,
             std::string name,
             std::string host,
             int port,
             int intervalSec,
             int failureThreshold,
             EndpointStatus status,
             int consecutiveFailures,
             bool enabled,
             std::optional<int> lastLatencyMs,
             std::optional<TimePoint> lastCheckedAt);

    static void validate(const std::string& name,
                         const std::string& host,
                         int port,
                         int intervalSec,
                         int failureThreshold);

    int id_ = 0;
    std::string name_;
    std::string host_;
    int port_ = 80;
    int intervalSec_ = 10;
    int failureThreshold_ = 3;
    EndpointStatus status_ = EndpointStatus::Unknown;
    int consecutiveFailures_ = 0;
    bool enabled_ = true;
    std::optional<int> lastLatencyMs_;
    std::optional<TimePoint> lastCheckedAt_;
};

} // namespace domain
