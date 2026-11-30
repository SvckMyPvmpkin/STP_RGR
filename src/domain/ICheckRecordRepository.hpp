#pragma once

#include "domain/CheckRecord.hpp"

#include <vector>

namespace domain {

class ICheckRecordRepository {
public:
    virtual ~ICheckRecordRepository() = default;

    virtual CheckRecord save(const CheckRecord& record) = 0;
    virtual std::vector<CheckRecord> findRecentByEndpoint(int endpointId, int limit = 50) = 0;
};

} // namespace domain
