#pragma once

#include <string>

namespace domain {

struct CheckOutcome {
    bool success = false;
    int latencyMs = 0;
    std::string errorMessage;
};

class IHealthChecker {
public:
    virtual ~IHealthChecker() = default;

    virtual CheckOutcome check(const std::string& host, int port, int timeoutMs = 2000) = 0;
};

} // namespace domain
