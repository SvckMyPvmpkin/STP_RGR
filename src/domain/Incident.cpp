#include "domain/Incident.hpp"

#include <stdexcept>
#include <utility>

namespace domain {

Incident::Incident(long long id,
                   int endpointId,
                   TimePoint startedAt,
                   std::optional<TimePoint> resolvedAt,
                   std::string summary)
    : id_(id)
    , endpointId_(endpointId)
    , startedAt_(startedAt)
    , resolvedAt_(resolvedAt)
    , summary_(std::move(summary)) {
    if (endpointId_ <= 0) {
        throw std::invalid_argument("Incident endpointId must be positive");
    }
    if (resolvedAt_.has_value() && *resolvedAt_ < startedAt_) {
        throw std::invalid_argument("Incident resolvedAt cannot be before startedAt");
    }
}

void Incident::resolve(TimePoint resolvedAt) {
    if (!isOpen()) {
        throw std::logic_error("Incident is already resolved");
    }
    resolvedAt_ = (resolvedAt < startedAt_) ? startedAt_ : resolvedAt;
}

std::chrono::seconds Incident::duration(TimePoint now) const {
    const TimePoint end = resolvedAt_.value_or(now);
    if (end <= startedAt_) {
        return std::chrono::seconds{0};
    }
    return std::chrono::duration_cast<std::chrono::seconds>(end - startedAt_);
}

} // namespace domain
