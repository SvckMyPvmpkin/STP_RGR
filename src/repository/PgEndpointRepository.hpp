#pragma once

#include "domain/IEndpointRepository.hpp"
#include "repository/DbConfig.hpp"

namespace repository {

class PgEndpointRepository final : public domain::IEndpointRepository {
public:
    explicit PgEndpointRepository(DbConfig config);

    domain::Endpoint create(const domain::Endpoint& endpoint) override;
    std::vector<domain::Endpoint> findAll() override;
    std::optional<domain::Endpoint> findById(int id) override;
    void update(const domain::Endpoint& endpoint) override;
    void remove(int id) override;

private:
    DbConfig config_;
};

} // namespace repository
