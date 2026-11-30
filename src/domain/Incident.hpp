#pragma once

#include <chrono>
#include <optional>
#include <string>

namespace domain {

class Incident {
public:
    using TimePoint = std::chrono::system_clock::time_point;

    Incident(long long id,
             int endpointId,
             TimePoint startedAt,
             std::optional<TimePoint> resolvedAt = std::nullopt,
             std::string summary = "");

    void resolve(TimePoint resolvedAt = std::chrono::system_clock::now());

    bool isOpen() const noexcept { return !resolvedAt_.has_value(); }
    std::chrono::seconds duration(TimePoint now = std::chrono::system_clock::now()) const;

    long long id() const noexcept { return id_; }
    int endpointId() const noexcept { return endpointId_; }
    TimePoint startedAt() const noexcept { return startedAt_; }
    std::optional<TimePoint> resolvedAt() const noexcept { return resolvedAt_; }
    const std::string& summary() const noexcept { return summary_; }

private:
    long long id_ = 0;
    int endpointId_ = 0;
    TimePoint startedAt_;
    std::optional<TimePoint> resolvedAt_;
    std::string summary_;
};

} // namespace domain
