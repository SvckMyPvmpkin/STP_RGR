#pragma once

#include "domain/CheckRecord.hpp"
#include "domain/Endpoint.hpp"
#include "domain/ICheckRecordRepository.hpp"
#include "domain/IEndpointRepository.hpp"
#include "domain/IHealthChecker.hpp"
#include "domain/IIncidentRepository.hpp"
#include "domain/Incident.hpp"

#include <mutex>
#include <string>
#include <vector>

namespace service {

class MonitorService {
public:
    MonitorService(domain::IEndpointRepository& endpointRepo,
                   domain::ICheckRecordRepository& checkRecordRepo,
                   domain::IIncidentRepository& incidentRepo,
                   domain::IHealthChecker& healthChecker);

    std::vector<domain::Endpoint> listEndpoints();

    domain::Endpoint addEndpoint(const std::string& name,
                                 const std::string& host,
                                 int port,
                                 int intervalSec,
                                 int failureThreshold,
                                 bool enabled);

    domain::Endpoint updateEndpoint(int id,
                                    const std::string& name,
                                    const std::string& host,
                                    int port,
                                    int intervalSec,
                                    int failureThreshold,
                                    bool enabled);

    void deleteEndpoint(int id);
    domain::Endpoint setEndpointEnabled(int id, bool enabled);

    std::vector<domain::CheckRecord> getRecentChecks(int endpointId, int limit = 50);
    std::vector<domain::Incident> getIncidents(int endpointId, int limit = 50);

    void checkEndpointNow(int endpointId);

    bool runDueChecks();

private:
    void executeCheckFor(int endpointId, const std::string& host, int port);

    domain::IEndpointRepository& endpointRepo_;
    domain::ICheckRecordRepository& checkRecordRepo_;
    domain::IIncidentRepository& incidentRepo_;
    domain::IHealthChecker& healthChecker_;

    mutable std::mutex mutex_;
};

} // namespace service