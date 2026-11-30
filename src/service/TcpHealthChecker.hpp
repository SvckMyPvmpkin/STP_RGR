#pragma once

#include "domain/IHealthChecker.hpp"

namespace service {

class TcpHealthChecker final : public domain::IHealthChecker {
public:
    domain::CheckOutcome check(const std::string& host,
                               int port,
                               int timeoutMs = 2000) override;
};

} // namespace service
