#include "repository/PgEndpointRepository.hpp"
#include "repository/PgHelpers.hpp"

#include <pqxx/pqxx>

#include <stdexcept>
#include <utility>

namespace repository {

namespace {

domain::Endpoint rowToEndpoint(const pqxx::row& row) {
    const int id = row["id"].as<int>();
    const std::string name = row["name"].as<std::string>();
    const std::string host = row["host"].as<std::string>();
    const int port = row["port"].as<int>();
    const int intervalSec = row["interval_sec"].as<int>();
    const int failureThreshold = row["failure_threshold"].as<int>();
    const auto status = domain::endpointStatusFromString(row["status"].as<std::string>());
    const int consecutiveFailures = row["consecutive_failures"].as<int>();
    const bool enabled = row["is_enabled"].as<bool>();

    std::optional<int> lastLatencyMs;
    if (!row["last_latency_ms"].is_null()) {
        lastLatencyMs = row["last_latency_ms"].as<int>();
    }

    std::optional<domain::Endpoint::TimePoint> lastCheckedAt;
    if (!row["last_checked_ms"].is_null()) {
        lastCheckedAt = detail::fromEpochMs(row["last_checked_ms"].as<long long>());
    }

    return domain::Endpoint::restore(id,
                                     name,
                                     host,
                                     port,
                                     intervalSec,
                                     failureThreshold,
                                     status,
                                     consecutiveFailures,
                                     enabled,
                                     lastLatencyMs,
                                     lastCheckedAt);
}

constexpr const char* kSelectColumns =
    "id, name, host, port, interval_sec, failure_threshold, "
    "status, consecutive_failures, is_enabled, last_latency_ms, "
    "(EXTRACT(EPOCH FROM last_checked_at) * 1000)::BIGINT AS last_checked_ms ";

} // namespace

PgEndpointRepository::PgEndpointRepository(DbConfig config)
    : config_(std::move(config)) {}

domain::Endpoint PgEndpointRepository::create(const domain::Endpoint& endpoint) {
    try {
        pqxx::connection conn(config_.connectionString());
        pqxx::work tx(conn);

        const pqxx::result res = tx.exec_params(
            "INSERT INTO endpoints "
            "(name, host, port, interval_sec, failure_threshold, status, "
            " consecutive_failures, is_enabled, last_latency_ms, last_checked_at) "
            "VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9, to_timestamp($10::DOUBLE PRECISION / 1000.0)) "
            "RETURNING id",
            endpoint.name(),
            endpoint.host(),
            endpoint.port(),
            endpoint.intervalSec(),
            endpoint.failureThreshold(),
            domain::toString(endpoint.status()),
            endpoint.consecutiveFailures(),
            endpoint.isEnabled(),
            endpoint.lastLatencyMs(),
            detail::toOptEpochMs(endpoint.lastCheckedAt()));

        const int newId = res[0]["id"].as<int>();
        tx.commit();

        domain::Endpoint created = endpoint;
        created.assignId(newId);
        return created;
    } catch (const std::exception& ex) {
        throw std::runtime_error(std::string("DB error (create endpoint): ") + ex.what());
    }
}

std::vector<domain::Endpoint> PgEndpointRepository::findAll() {
    try {
        pqxx::connection conn(config_.connectionString());
        pqxx::read_transaction tx(conn);

        const std::string sql =
            std::string("SELECT ") + kSelectColumns + "FROM endpoints ORDER BY id ASC";
        const pqxx::result res = tx.exec(sql);

        std::vector<domain::Endpoint> endpoints;
        endpoints.reserve(res.size());
        for (const auto& row : res) {
            endpoints.push_back(rowToEndpoint(row));
        }
        return endpoints;
    } catch (const std::exception& ex) {
        throw std::runtime_error(std::string("DB error (findAll endpoints): ") + ex.what());
    }
}

std::optional<domain::Endpoint> PgEndpointRepository::findById(int id) {
    try {
        pqxx::connection conn(config_.connectionString());
        pqxx::read_transaction tx(conn);

        const std::string sql =
            std::string("SELECT ") + kSelectColumns + "FROM endpoints WHERE id = $1";
        const pqxx::result res = tx.exec_params(sql, id);
        if (res.empty()) {
            return std::nullopt;
        }
        return rowToEndpoint(res[0]);
    } catch (const std::exception& ex) {
        throw std::runtime_error(std::string("DB error (findById endpoint): ") + ex.what());
    }
}

void PgEndpointRepository::update(const domain::Endpoint& endpoint) {
    try {
        pqxx::connection conn(config_.connectionString());
        pqxx::work tx(conn);

        const pqxx::result res = tx.exec_params(
            "UPDATE endpoints SET "
            "name = $1, host = $2, port = $3, interval_sec = $4, failure_threshold = $5, "
            "status = $6, consecutive_failures = $7, is_enabled = $8, "
            "last_latency_ms = $9, last_checked_at = to_timestamp($10::DOUBLE PRECISION / 1000.0) "
            "WHERE id = $11",
            endpoint.name(),
            endpoint.host(),
            endpoint.port(),
            endpoint.intervalSec(),
            endpoint.failureThreshold(),
            domain::toString(endpoint.status()),
            endpoint.consecutiveFailures(),
            endpoint.isEnabled(),
            endpoint.lastLatencyMs(),
            detail::toOptEpochMs(endpoint.lastCheckedAt()),
            endpoint.id());

        if (res.affected_rows() == 0) {
            throw std::runtime_error("Endpoint not found for update");
        }
        tx.commit();
    } catch (const std::exception& ex) {
        throw std::runtime_error(std::string("DB error (update endpoint): ") + ex.what());
    }
}

void PgEndpointRepository::remove(int id) {
    try {
        pqxx::connection conn(config_.connectionString());
        pqxx::work tx(conn);

        tx.exec_params("DELETE FROM endpoints WHERE id = $1", id);
        tx.commit();
    } catch (const std::exception& ex) {
        throw std::runtime_error(std::string("DB error (remove endpoint): ") + ex.what());
    }
}

} // namespace repository
