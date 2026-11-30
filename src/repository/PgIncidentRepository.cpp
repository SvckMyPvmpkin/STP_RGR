#include "repository/PgIncidentRepository.hpp"
#include "repository/PgHelpers.hpp"

#include <pqxx/pqxx>

#include <stdexcept>
#include <utility>

namespace repository {

namespace {

domain::Incident rowToIncident(const pqxx::row& row) {
    std::optional<domain::Incident::TimePoint> resolvedAt;
    if (!row["resolved_ms"].is_null()) {
        resolvedAt = detail::fromEpochMs(row["resolved_ms"].as<long long>());
    }

    return domain::Incident(
        row["id"].as<long long>(),
        row["endpoint_id"].as<int>(),
        detail::fromEpochMs(row["started_ms"].as<long long>()),
        resolvedAt,
        row["summary"].as<std::string>());
}

} // namespace

PgIncidentRepository::PgIncidentRepository(DbConfig config)
    : config_(std::move(config)) {}

domain::Incident PgIncidentRepository::create(const domain::Incident& incident) {
    try {
        pqxx::connection conn(config_.connectionString());
        pqxx::work tx(conn);

        const pqxx::result res = tx.exec_params(
            "INSERT INTO incidents (endpoint_id, started_at, resolved_at, summary) "
            "VALUES ($1, to_timestamp($2::DOUBLE PRECISION / 1000.0), "
            "        to_timestamp($3::DOUBLE PRECISION / 1000.0), $4) "
            "RETURNING id",
            incident.endpointId(),
            detail::toEpochMs(incident.startedAt()),
            detail::toOptEpochMs(incident.resolvedAt()),
            incident.summary());

        const long long newId = res[0]["id"].as<long long>();
        tx.commit();

        return domain::Incident(newId,
                                incident.endpointId(),
                                incident.startedAt(),
                                incident.resolvedAt(),
                                incident.summary());
    } catch (const std::exception& ex) {
        throw std::runtime_error(std::string("DB error (create incident): ") + ex.what());
    }
}

std::optional<domain::Incident> PgIncidentRepository::findOpenByEndpoint(int endpointId) {
    try {
        pqxx::connection conn(config_.connectionString());
        pqxx::read_transaction tx(conn);

        const pqxx::result res = tx.exec_params(
            "SELECT id, endpoint_id, "
            "(EXTRACT(EPOCH FROM started_at) * 1000)::BIGINT AS started_ms, "
            "(EXTRACT(EPOCH FROM resolved_at) * 1000)::BIGINT AS resolved_ms, "
            "summary "
            "FROM incidents "
            "WHERE endpoint_id = $1 AND resolved_at IS NULL "
            "LIMIT 1",
            endpointId);

        if (res.empty()) {
            return std::nullopt;
        }
        return rowToIncident(res[0]);
    } catch (const std::exception& ex) {
        throw std::runtime_error(std::string("DB error (findOpenByEndpoint): ") + ex.what());
    }
}

void PgIncidentRepository::update(const domain::Incident& incident) {
    try {
        pqxx::connection conn(config_.connectionString());
        pqxx::work tx(conn);

        const pqxx::result res = tx.exec_params(
            "UPDATE incidents SET resolved_at = to_timestamp($1::DOUBLE PRECISION / 1000.0), "
            "summary = $2 WHERE id = $3",
            detail::toOptEpochMs(incident.resolvedAt()),
            incident.summary(),
            incident.id());

        if (res.affected_rows() == 0) {
            throw std::runtime_error("Incident not found for update");
        }
        tx.commit();
    } catch (const std::exception& ex) {
        throw std::runtime_error(std::string("DB error (update incident): ") + ex.what());
    }
}

std::vector<domain::Incident> PgIncidentRepository::findByEndpoint(int endpointId, int limit) {
    try {
        pqxx::connection conn(config_.connectionString());
        pqxx::read_transaction tx(conn);


        const pqxx::result res = tx.exec_params(
            "SELECT id, endpoint_id, "
            "(EXTRACT(EPOCH FROM started_at) * 1000)::BIGINT AS started_ms, "
            "(EXTRACT(EPOCH FROM resolved_at) * 1000)::BIGINT AS resolved_ms, "
            "summary "
            "FROM incidents "
            "WHERE endpoint_id = $1 "
            "ORDER BY started_at DESC, id DESC "
            "LIMIT $2",
            endpointId,
            limit);

        std::vector<domain::Incident> incidents;
        incidents.reserve(res.size());
        for (const auto& row : res) {
            incidents.push_back(rowToIncident(row));
        }
        return incidents;
    } catch (const std::exception& ex) {
        throw std::runtime_error(std::string("DB error (findByEndpoint incidents): ") + ex.what());
    }
}

} // namespace repository
