#pragma once

#include <string>

namespace repository {

class DbConfig {
public:
    DbConfig(std::string host,
             int port,
             std::string dbName,
             std::string user,
             std::string password);

    static DbConfig loadFromEnvAndFile(const std::string& envFilePath = ".env");

    std::string connectionString() const;

    const std::string& host() const noexcept { return host_; }
    int port() const noexcept { return port_; }
    const std::string& dbName() const noexcept { return dbName_; }
    const std::string& user() const noexcept { return user_; }

private:
    std::string host_;
    int port_ = 5432;
    std::string dbName_;
    std::string user_;
    std::string password_;
};

} // namespace repository
