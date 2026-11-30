#pragma once

#include "domain/ICheckRecordRepository.hpp"
#include "repository/DbConfig.hpp"

namespace repository {

class PgCheckRecordRepository final : public domain::ICheckRecordRepository {
public:
    explicit PgCheckRecordRepository(DbConfig config);

    domain::CheckRecord save(const domain::CheckRecord& record) override;
    std::vector<domain::CheckRecord> findRecentByEndpoint(int endpointId, int limit = 50) override;

private:
    DbConfig config_;
};

} // namespace repository
