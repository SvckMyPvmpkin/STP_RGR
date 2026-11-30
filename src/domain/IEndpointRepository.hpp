#pragma once

#include "domain/Endpoint.hpp"

#include <optional>
#include <vector>

namespace domain {

class IEndpointRepository {
public:
    virtual ~IEndpointRepository() = default;

    virtual Endpoint create(const Endpoint& endpoint) = 0;
    virtual std::vector<Endpoint> findAll() = 0;
    virtual std::optional<Endpoint> findById(int id) = 0;
    virtual void update(const Endpoint& endpoint) = 0;
    virtual void remove(int id) = 0;
};

} // namespace domain
