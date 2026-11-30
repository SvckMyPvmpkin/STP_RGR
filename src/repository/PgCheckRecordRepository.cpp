#include "repository/PgCheckRecordRepository.hpp"
#include "repository/PgHelpers.hpp"

#include <pqxx/pqxx>

#include <stdexcept>
#include <utility>

namespace repository {

PgCheckRecordRepository::PgCheckRecordRepository(DbConfig config)
    : config_(std::move(config)) {}

domain::CheckRecord PgCheckRecordRepository::save(const domain::CheckRecord& record) {
    try {
        pqxx::connection conn(config_.connectionString());
        pqxx::work tx(conn);

        const pqxx::result res = tx.exec_params(
            "INSERT INTO check_records (endpoint_id, checked_at, is_success, latency_ms, error_message) "
            "VALUES ($1, to_timestamp($2::DOUBLE PRECISION / 1000.0), $3, $4, $5) "
            "RETURNING id",
            record.endpointId(),
            detail::toEpochMs(record.checkedAt()),
            record.isSuccess(),
            record.latencyMs(),
            record.errorMessage());

        const long long newId = res[0]["id"].as<long long>();
        tx.commit();

        return domain::CheckRecord(newId,
                                   record.endpointId(),
                                   record.checkedAt(),
                                   record.isSuccess(),
                                   record.latencyMs(),
                                   record.errorMessage());
    } catch (const std::exception& ex) {
        throw std::runtime_error(std::string("DB error (save check record): ") + ex.what());
    }
}

std::vector<domain::CheckRecord> PgCheckRecordRepository::findRecentByEndpoint(int endpointId, int limit) {
    try {
        pqxx::connection conn(config_.connectionString());
        pqxx::read_transaction tx(conn);

        const pqxx::result res = tx.exec_params(
            "SELECT id, endpoint_id, "
            "(EXTRACT(EPOCH FROM checked_at) * 1000)::BIGINT AS checked_ms, "
            "is_success, latency_ms, error_message "
            "FROM check_records "
            "WHERE endpoint_id = $1 "
            "ORDER BY checked_at DESC, id DESC "
            "LIMIT $2",
            endpointId,
            limit);

        std::vector<domain::CheckRecord> records;
        records.reserve(res.size());
        for (const auto& row : res) {
            records.emplace_back(
                row["id"].as<long long>(),
                row["endpoint_id"].as<int>(),
                detail::fromEpochMs(row["checked_ms"].as<long long>()),
                row["is_success"].as<bool>(),
                row["latency_ms"].as<int>(),
                row["error_message"].as<std::string>());
        }
        return records;
    } catch (const std::exception& ex) {
        throw std::runtime_error(std::string("DB error (findRecentByEndpoint): ") + ex.what());
    }
}

} // namespace repository
