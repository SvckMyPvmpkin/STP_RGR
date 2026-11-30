#pragma once

#include <chrono>
#include <stdexcept>
#include <string>
#include <utility>

namespace domain {

class CheckRecord {
public:
    using TimePoint = std::chrono::system_clock::time_point;

    CheckRecord(long long id,
                int endpointId,
                TimePoint checkedAt,
                bool success,
                int latencyMs,
                std::string errorMessage = "")
        : id_(id)
        , endpointId_(endpointId)
        , checkedAt_(checkedAt)
        , success_(success)
        , latencyMs_(latencyMs)
        , errorMessage_(std::move(errorMessage)) {
        if (endpointId_ <= 0) {
            throw std::invalid_argument("CheckRecord endpointId must be positive");
        }
        if (latencyMs_ < 0) {
            throw std::invalid_argument("CheckRecord latencyMs cannot be negative");
        }
    }

    long long id() const noexcept { return id_; }
    int endpointId() const noexcept { return endpointId_; }
    TimePoint checkedAt() const noexcept { return checkedAt_; }
    bool isSuccess() const noexcept { return success_; }
    int latencyMs() const noexcept { return latencyMs_; }
    const std::string& errorMessage() const noexcept { return errorMessage_; }

private:
    long long id_ = 0;
    int endpointId_ = 0;
    TimePoint checkedAt_;
    bool success_ = false;
    int latencyMs_ = 0;
    std::string errorMessage_;
};

} // namespace domain
