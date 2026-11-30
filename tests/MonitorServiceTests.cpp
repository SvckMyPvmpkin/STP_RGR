#include "domain/ICheckRecordRepository.hpp"
#include "domain/IEndpointRepository.hpp"
#include "domain/IHealthChecker.hpp"
#include "domain/IIncidentRepository.hpp"
#include "service/MonitorService.hpp"

#include <algorithm>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

namespace {

int g_failures = 0;

void check(bool condition, const std::string& expr, int line) {
    if (!condition) {
        std::cerr << "[FAIL] Line " << line << ": " << expr << '\n';
        ++g_failures;
    }
}

#define CHECK(cond) check((cond), #cond, __LINE__)

class FakeEndpointRepo final : public domain::IEndpointRepository {
public:
    domain::Endpoint create(const domain::Endpoint& endpoint) override {
        domain::Endpoint copy = endpoint;
        copy.assignId(nextId_++);
        items_.push_back(copy);
        return copy;
    }

    std::vector<domain::Endpoint> findAll() override {
        return items_;
    }

    std::optional<domain::Endpoint> findById(int id) override {
        for (const auto& ep : items_) {
            if (ep.id() == id) {
                return ep;
            }
        }
        return std::nullopt;
    }

    void update(const domain::Endpoint& endpoint) override {
        for (auto& ep : items_) {
            if (ep.id() == endpoint.id()) {
                ep = endpoint;
                return;
            }
        }
    }

    void remove(int id) override {
        items_.erase(
            std::remove_if(items_.begin(), items_.end(),
                           [id](const domain::Endpoint& ep) { return ep.id() == id; }),
            items_.end());
    }

private:
    int nextId_ = 1;
    std::vector<domain::Endpoint> items_;
};

class FakeCheckRepo final : public domain::ICheckRecordRepository {
public:
    domain::CheckRecord save(const domain::CheckRecord& record) override {
        domain::CheckRecord stored(
            nextId_++,
            record.endpointId(),
            record.checkedAt(),
            record.isSuccess(),
            record.latencyMs(),
            record.errorMessage());
        items_.push_back(stored);
        return stored;
    }

    std::vector<domain::CheckRecord> findRecentByEndpoint(int endpointId, int limit) override {
        std::vector<domain::CheckRecord> out;
        for (auto it = items_.rbegin(); it != items_.rend(); ++it) {
            if (it->endpointId() == endpointId) {
                out.push_back(*it);
                if (static_cast<int>(out.size()) >= limit) {
                    break;
                }
            }
        }
        return out;
    }

private:
    long long nextId_ = 1;
    std::vector<domain::CheckRecord> items_;
};

class FakeIncidentRepo final : public domain::IIncidentRepository {
public:
    domain::Incident create(const domain::Incident& incident) override {
        domain::Incident stored(
            nextId_++,
            incident.endpointId(),
            incident.startedAt(),
            incident.resolvedAt(),
            incident.summary());
        items_.push_back(stored);
        return stored;
    }

    std::optional<domain::Incident> findOpenByEndpoint(int endpointId) override {
        for (const auto& inc : items_) {
            if (inc.endpointId() == endpointId && inc.isOpen()) {
                return inc;
            }
        }
        return std::nullopt;
    }

    void update(const domain::Incident& incident) override {
        for (auto& inc : items_) {
            if (inc.id() == incident.id()) {
                inc = incident;
                return;
            }
        }
    }

    std::vector<domain::Incident> findByEndpoint(int endpointId, int limit) override {
        std::vector<domain::Incident> out;
        for (auto it = items_.rbegin(); it != items_.rend(); ++it) {
            if (it->endpointId() == endpointId) {
                out.push_back(*it);
                if (static_cast<int>(out.size()) >= limit) {
                    break;
                }
            }
        }
        return out;
    }

private:
    long long nextId_ = 1;
    std::vector<domain::Incident> items_;
};

class MockHealthChecker final : public domain::IHealthChecker {
public:
    domain::CheckOutcome nextOutcome{true, 10, ""};
    int callsCount = 0;

    domain::CheckOutcome check(const std::string& /*host*/,
                               int /*port*/,
                               int /*timeoutMs*/) override {
        ++callsCount;
        return nextOutcome;
    }
};

void testIncidentCreationAndResolutionThroughService() {
    FakeEndpointRepo epRepo;
    FakeCheckRepo checkRepo;
    FakeIncidentRepo incRepo;
    MockHealthChecker checker;

    service::MonitorService svc(epRepo, checkRepo, incRepo, checker);
    auto ep = svc.addEndpoint("API", "127.0.0.1", 8080, 10, 2, true);

    // 2 падения подряд -> статус Down и 1 открытый инцидент
    checker.nextOutcome = {false, 0, "Connection refused"};
    svc.checkEndpointNow(ep.id());
    svc.checkEndpointNow(ep.id());

    auto list = svc.listEndpoints();
    CHECK(list.size() == 1);
    CHECK(list[0].status() == domain::EndpointStatus::Down);

    auto incidents = svc.getIncidents(ep.id());
    CHECK(incidents.size() == 1);
    CHECK(incidents[0].isOpen());

    // 3-е падение не дублирует открытый инцидент
    svc.checkEndpointNow(ep.id());
    CHECK(svc.getIncidents(ep.id()).size() == 1);

    // Восстановление закрывает инцидент
    checker.nextOutcome = {true, 5, ""};
    svc.checkEndpointNow(ep.id());

    list = svc.listEndpoints();
    CHECK(list[0].status() == domain::EndpointStatus::Healthy);
    incidents = svc.getIncidents(ep.id());
    CHECK(incidents.size() == 1);
    CHECK(!incidents[0].isOpen());
    CHECK(svc.getRecentChecks(ep.id()).size() == 4);
}

void testPausedEndpointsAreSkippedByScheduler() {
    FakeEndpointRepo epRepo;
    FakeCheckRepo checkRepo;
    FakeIncidentRepo incRepo;
    MockHealthChecker checker;

    service::MonitorService svc(epRepo, checkRepo, incRepo, checker);
    svc.addEndpoint("Active", "127.0.0.1", 80, 10, 2, true);
    svc.addEndpoint("Paused", "127.0.0.1", 81, 10, 2, false);

    const bool ran = svc.runDueChecks();
    CHECK(ran);
    CHECK(checker.callsCount == 1);
}

} // namespace

int main() {
    testIncidentCreationAndResolutionThroughService();
    testPausedEndpointsAreSkippedByScheduler();

    if (g_failures > 0) {
        std::cerr << g_failures << " test check(s) failed.\n";
        return 1;
    }
    std::cout << "All MonitorServiceTests passed.\n";
    return 0;
}
