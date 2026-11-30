#include "domain/Endpoint.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <utility>

namespace domain {

namespace {

bool isBlank(const std::string& s) {
    return std::all_of(s.begin(), s.end(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
    });
}

bool containsWhitespace(const std::string& s) {
    return std::any_of(s.begin(), s.end(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
    });
}

} // namespace

Endpoint::Endpoint(std::string name,
                   std::string host,
                   int port,
                   int intervalSec,
                   int failureThreshold,
                   bool enabled)
    : Endpoint(0,
               std::move(name),
               std::move(host),
               port,
               intervalSec,
               failureThreshold,
               EndpointStatus::Unknown,
               0,
               enabled,
               std::nullopt,
               std::nullopt) {}

Endpoint::Endpoint(int id,
                   std::string name,
                   std::string host,
                   int port,
                   int intervalSec,
                   int failureThreshold,
                   EndpointStatus status,
                   int consecutiveFailures,
                   bool enabled,
                   std::optional<int> lastLatencyMs,
                   std::optional<TimePoint> lastCheckedAt)
    : id_(id)
    , name_(std::move(name))
    , host_(std::move(host))
    , port_(port)
    , intervalSec_(intervalSec)
    , failureThreshold_(failureThreshold)
    , status_(status)
    , consecutiveFailures_(consecutiveFailures)
    , enabled_(enabled)
    , lastLatencyMs_(lastLatencyMs)
    , lastCheckedAt_(lastCheckedAt) {
    validate(name_, host_, port_, intervalSec_, failureThreshold_);
    if (consecutiveFailures_ < 0) {
        throw std::invalid_argument("Consecutive failures cannot be negative");
    }
}

Endpoint Endpoint::restore(int id,
                           std::string name,
                           std::string host,
                           int port,
                           int intervalSec,
                           int failureThreshold,
                           EndpointStatus status,
                           int consecutiveFailures,
                           bool enabled,
                           std::optional<int> lastLatencyMs,
                           std::optional<TimePoint> lastCheckedAt) {
    if (id <= 0) {
        throw std::invalid_argument("Restored Endpoint must have positive id");
    }
    return Endpoint(id,
                    std::move(name),
                    std::move(host),
                    port,
                    intervalSec,
                    failureThreshold,
                    status,
                    consecutiveFailures,
                    enabled,
                    lastLatencyMs,
                    lastCheckedAt);
}

void Endpoint::validate(const std::string& name,
                        const std::string& host,
                        int port,
                        int intervalSec,
                        int failureThreshold) {
    if (isBlank(name)) {
        throw std::invalid_argument("Service name cannot be empty");
    }
    if (isBlank(host) || containsWhitespace(host)) {
        throw std::invalid_argument("Host cannot be empty or contain spaces");
    }
    if (port < 1 || port > 65535) {
        throw std::invalid_argument("Port must be in range 1..65535");
    }
    if (intervalSec <= 0) {
        throw std::invalid_argument("Check interval must be greater than 0");
    }
    if (failureThreshold <= 0) {
        throw std::invalid_argument("Failure threshold must be greater than 0");
    }
}

CheckTransition Endpoint::applyCheckResult(bool success, int latencyMs, TimePoint checkedAt) {
    lastCheckedAt_ = checkedAt;


    if (success) {
        const bool wasDown = (status_ == EndpointStatus::Down);
        consecutiveFailures_ = 0;
        status_ = EndpointStatus::Healthy;
        lastLatencyMs_ = (latencyMs >= 0) ? latencyMs : 0;
        return CheckTransition{false, wasDown};
    }

    lastLatencyMs_ = std::nullopt;
    ++consecutiveFailures_;

    const bool wasDown = (status_ == EndpointStatus::Down);
    if (consecutiveFailures_ >= failureThreshold_) {
        status_ = EndpointStatus::Down;
        return CheckTransition{!wasDown, false};
    }

    status_ = EndpointStatus::Degraded;
    return CheckTransition{false, false};
}

void Endpoint::updateSettings(std::string name,
                              std::string host,
                              int port,
                              int intervalSec,
                              int failureThreshold) {
    validate(name, host, port, intervalSec, failureThreshold);
    name_ = std::move(name);
    host_ = std::move(host);
    port_ = port;
    intervalSec_ = intervalSec;
    failureThreshold_ = failureThreshold;
}

void Endpoint::pause() {
    enabled_ = false;
}

void Endpoint::resume() {
    enabled_ = true;
}

void Endpoint::assignId(int id) {
    if (id <= 0) {
        throw std::invalid_argument("Assigned Endpoint id must be positive");
    }
    id_ = id;
}

} // namespace domain
