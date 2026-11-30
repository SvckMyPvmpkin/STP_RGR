#pragma once

#include "domain/IIncidentRepository.hpp"
#include "repository/DbConfig.hpp"

namespace repository {

class PgIncidentRepository final : public domain::IIncidentRepository {
public:
    explicit PgIncidentRepository(DbConfig config);

    domain::Incident create(const domain::Incident& incident) override;
    std::optional<domain::Incident> findOpenByEndpoint(int endpointId) override;
    void update(const domain::Incident& incident) override;
    std::vector<domain::Incident> findByEndpoint(int endpointId, int limit = 50) override;

private:
    DbConfig config_;
};

} // namespace repository
