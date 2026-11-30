#include "domain/Endpoint.hpp"
#include "domain/Incident.hpp"

#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

int g_failures = 0;

void check(bool condition, const std::string& expr, int line) {
    if (!condition) {
        std::cerr << "[FAIL] Line " << line << ": " << expr << '\n';
        ++g_failures;
    }
}

template <typename Ex, typename Fn>
void checkThrows(Fn&& fn, const std::string& expr, int line) {
    try {
        fn();
        std::cerr << "[FAIL] Line " << line << ": expected exception in " << expr << '\n';
        ++g_failures;
    } catch (const Ex&) {
        // OK
    } catch (...) {
        std::cerr << "[FAIL] Line " << line << ": unexpected exception type in " << expr << '\n';
        ++g_failures;
    }
}

#define CHECK(cond) check((cond), #cond, __LINE__)
#define CHECK_THROWS(ex, expr) checkThrows<ex>([&]() { expr; }, #expr, __LINE__)

void testValidation() {
    CHECK_THROWS(std::invalid_argument, domain::Endpoint("", "127.0.0.1", 80));
    CHECK_THROWS(std::invalid_argument, domain::Endpoint("   ", "127.0.0.1", 80));
    CHECK_THROWS(std::invalid_argument, domain::Endpoint("API", "bad host", 80));
    CHECK_THROWS(std::invalid_argument, domain::Endpoint("API", "127.0.0.1", 0));
    CHECK_THROWS(std::invalid_argument, domain::Endpoint("API", "127.0.0.1", 70000));
    CHECK_THROWS(std::invalid_argument, domain::Endpoint("API", "127.0.0.1", 80, 0, 3));
    CHECK_THROWS(std::invalid_argument, domain::Endpoint("API", "127.0.0.1", 80, 10, 0));

    domain::Endpoint valid("Postgres", "127.0.0.1", 5432, 10, 3, true);
    CHECK(valid.status() == domain::EndpointStatus::Unknown);
    CHECK(valid.consecutiveFailures() == 0);
}

void testStateTransitions() {
    domain::Endpoint ep("Web", "127.0.0.1", 8080, 10, 2, true);

    // 1. Успешная проверка -> Healthy
    auto t1 = ep.applyCheckResult(true, 15);
    CHECK(ep.status() == domain::EndpointStatus::Healthy);
    CHECK(ep.lastLatencyMs() == 15);
    CHECK(!t1.incidentOpened && !t1.incidentResolved);

    // 2. Первый сбой (порог 2) -> Degraded, инцидент ещё не открыт
    auto t2 = ep.applyCheckResult(false, 0);
    CHECK(ep.status() == domain::EndpointStatus::Degraded);
    CHECK(ep.consecutiveFailures() == 1);
    CHECK(!ep.lastLatencyMs().has_value());
    CHECK(!t2.incidentOpened && !t2.incidentResolved);

    // 3. Второй сбой подряд -> Down, открывается инцидент
    auto t3 = ep.applyCheckResult(false, 0);
    CHECK(ep.status() == domain::EndpointStatus::Down);
    CHECK(ep.consecutiveFailures() == 2);
    CHECK(t3.incidentOpened && !t3.incidentResolved);

    // 4. Третий сбой подряд -> остаётся Down, повторный инцидент НЕ открывается
    auto t4 = ep.applyCheckResult(false, 0);
    CHECK(ep.status() == domain::EndpointStatus::Down);
    CHECK(!t4.incidentOpened && !t4.incidentResolved);

    // 5. Восстановление -> Healthy, инцидент закрывается
    auto t5 = ep.applyCheckResult(true, 7);
    CHECK(ep.status() == domain::EndpointStatus::Healthy);
    CHECK(ep.consecutiveFailures() == 0);
    CHECK(!t5.incidentOpened && t5.incidentResolved);
}

void testIncidentLifecycle() {
    const auto start = std::chrono::system_clock::now();
    domain::Incident inc(1, 10, start, std::nullopt, "Connection refused");
    CHECK(inc.isOpen());

    inc.resolve(start + std::chrono::seconds(42));
    CHECK(!inc.isOpen());
    CHECK(inc.duration().count() == 42);

    // Повторное закрытие уже закрытого инцидента запрещено
    CHECK_THROWS(std::logic_error, inc.resolve(start + std::chrono::seconds(50)));
}

} // namespace

int main() {
    testValidation();
    testStateTransitions();
    testIncidentLifecycle();

    if (g_failures > 0) {
        std::cerr << g_failures << " test check(s) failed.\n";
        return 1;
    }
    std::cout << "All EndpointTests passed.\n";
    return 0;
}
