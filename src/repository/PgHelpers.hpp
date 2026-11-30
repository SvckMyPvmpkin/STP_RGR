#pragma once

#include <chrono>
#include <optional>

namespace repository::detail {

using SysTimePoint = std::chrono::system_clock::time_point;

inline long long toEpochMs(SysTimePoint tp) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        tp.time_since_epoch()).count();
}

inline std::optional<long long> toOptEpochMs(const std::optional<SysTimePoint>& tp) {
    if (!tp.has_value()) {
        return std::nullopt;
    }
    return toEpochMs(*tp);
}

inline SysTimePoint fromEpochMs(long long ms) {
    return SysTimePoint{
        std::chrono::duration_cast<SysTimePoint::duration>(std::chrono::milliseconds{ms})
    };
}

} // namespace repository::detail
