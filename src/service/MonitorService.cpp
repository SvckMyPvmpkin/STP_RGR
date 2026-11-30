#include "service/MonitorService.hpp"

#include <chrono>
#include <stdexcept>
#include <tuple>

namespace service {

MonitorService::MonitorService(domain::IEndpointRepository& endpointRepo,
                               domain::ICheckRecordRepository& checkRecordRepo,
                               domain::IIncidentRepository& incidentRepo,
                               domain::IHealthChecker& healthChecker)
    : endpointRepo_(endpointRepo)
    , checkRecordRepo_(checkRecordRepo)
    , incidentRepo_(incidentRepo)
    , healthChecker_(healthChecker) {}

std::vector<domain::Endpoint> MonitorService::listEndpoints() {
    std::lock_guard<std::mutex> lock(mutex_);
    return endpointRepo_.findAll();
}

domain::Endpoint MonitorService::addEndpoint(const std::string& name,
                                             const std::string& host,
                                             int port,
                                             int intervalSec,
                                             int failureThreshold,
                                             bool enabled) {
    domain::Endpoint endpoint(name, host, port, intervalSec, failureThreshold, enabled);
    std::lock_guard<std::mutex> lock(mutex_);
    return endpointRepo_.create(endpoint);
}

domain::Endpoint MonitorService::updateEndpoint(int id,
                                                const std::string& name,
                                                const std::string& host,
                                                int port,
                                                int intervalSec,
                                                int failureThreshold,
                                                bool enabled) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto existing = endpointRepo_.findById(id);
    if (!existing.has_value()) {
        throw std::runtime_error("Service not found");
    }

    existing->updateSettings(name, host, port, intervalSec, failureThreshold);
    if (enabled) {
        existing->resume();
    } else {
        existing->pause();
    }
    endpointRepo_.update(*existing);
    return *existing;
}

void MonitorService::deleteEndpoint(int id) {
    std::lock_guard<std::mutex> lock(mutex_);
    endpointRepo_.remove(id);
}

domain::Endpoint MonitorService::setEndpointEnabled(int id, bool enabled) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto existing = endpointRepo_.findById(id);
    if (!existing.has_value()) {
        throw std::runtime_error("Service not found");
    }
    if (enabled) {
        existing->resume();
    } else {
        existing->pause();
    }
    endpointRepo_.update(*existing);
    return *existing;
}

std::vector<domain::CheckRecord> MonitorService::getRecentChecks(int endpointId, int limit) {
    std::lock_guard<std::mutex> lock(mutex_);
    return checkRecordRepo_.findRecentByEndpoint(endpointId, limit);
}

std::vector<domain::Incident> MonitorService::getIncidents(int endpointId, int limit) {
    std::lock_guard<std::mutex> lock(mutex_);
    return incidentRepo_.findByEndpoint(endpointId, limit);
}

void MonitorService::checkEndpointNow(int endpointId) {
    std::string host;
    int port = 0;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto existing = endpointRepo_.findById(endpointId);
        if (!existing.has_value()) {
            throw std::runtime_error("Service not found");
        }
        host = existing->host();
        port = existing->port();
    }
    executeCheckFor(endpointId, host, port);
}

bool MonitorService::runDueChecks() {
    struct Target {
        int id;
        std::string host;
        int port;
    };

    std::vector<Target> dueTargets;
    const auto now = std::chrono::system_clock::now();

    {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto all = endpointRepo_.findAll();
        for (const auto& ep : all) {
            if (!ep.isEnabled()) {
                continue;
            }
            const bool isDue = !ep.lastCheckedAt().has_value() ||
                (now >= *ep.lastCheckedAt() + std::chrono::seconds(ep.intervalSec()));
            if (isDue) {
                dueTargets.push_back(Target{ep.id(), ep.host(), ep.port()});
            }
        }
    }

    for (const auto& target : dueTargets) {
        executeCheckFor(target.id, target.host, target.port);
    }
    return !dueTargets.empty();
}

void MonitorService::executeCheckFor(int endpointId, const std::string& host, int port) {
    const domain::CheckOutcome outcome = healthChecker_.check(host, port);
    const auto checkedAt = std::chrono::system_clock::now();

    std::lock_guard<std::mutex> lock(mutex_);
    auto current = endpointRepo_.findById(endpointId);
    if (!current.has_value()) {
        return;
    }

    const domain::CheckTransition transition =
        current->applyCheckResult(outcome.success, outcome.latencyMs, checkedAt);

    endpointRepo_.update(*current);
    checkRecordRepo_.save(domain::CheckRecord(
        0,
        endpointId,
        checkedAt,
        outcome.success,
        outcome.latencyMs,
        outcome.errorMessage));

    if (transition.incidentOpened) {
        if (!incidentRepo_.findOpenByEndpoint(endpointId).has_value()) {
            const std::string reason = outcome.errorMessage.empty()
                ? "Service unreachable"
                : outcome.errorMessage;
            incidentRepo_.create(domain::Incident(
                0,
                endpointId,
                checkedAt,
                std::nullopt,
                reason));
        }
    } else if (transition.incidentResolved) {
        if (auto openIncident = incidentRepo_.findOpenByEndpoint(endpointId)) {
            openIncident->resolve(checkedAt);
            incidentRepo_.update(*openIncident);
        }
    }
}

} // namespace service