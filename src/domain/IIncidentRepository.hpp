#pragma once

#include "domain/Incident.hpp"

#include <optional>
#include <vector>

namespace domain {

class IIncidentRepository {
public:
    virtual ~IIncidentRepository() = default;

    virtual Incident create(const Incident& incident) = 0;
    virtual std::optional<Incident> findOpenByEndpoint(int endpointId) = 0;
    virtual void update(const Incident& incident) = 0;
    virtual std::vector<Incident> findByEndpoint(int endpointId, int limit = 50) = 0;
};

} // namespace domain
