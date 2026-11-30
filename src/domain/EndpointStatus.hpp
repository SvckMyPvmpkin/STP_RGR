#pragma once

#include <stdexcept>
#include <string>

namespace domain {

enum class EndpointStatus {
    Unknown,
    Healthy,
    Degraded,
    Down
};

inline std::string toString(EndpointStatus status) {
    switch (status) {
        case EndpointStatus::Unknown:  return "Unknown";
        case EndpointStatus::Healthy:  return "Healthy";
        case EndpointStatus::Degraded: return "Degraded";
        case EndpointStatus::Down:     return "Down";
    }
    return "Unknown";
}

inline EndpointStatus endpointStatusFromString(const std::string& value) {
    if (value == "Unknown")  return EndpointStatus::Unknown;
    if (value == "Healthy")  return EndpointStatus::Healthy;
    if (value == "Degraded") return EndpointStatus::Degraded;
    if (value == "Down")     return EndpointStatus::Down;
    throw std::invalid_argument("Unknown EndpointStatus: " + value);
}

} // namespace domain
