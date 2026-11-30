#include "repository/DbConfig.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace repository {

namespace {

std::string trim(std::string s) {
    auto notSpace = [](unsigned char ch) { return std::isspace(ch) == 0; };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
    s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
    return s;
}

std::unordered_map<std::string, std::string> parseEnvFile(const std::string& path) {
    std::unordered_map<std::string, std::string> values;
    std::ifstream file(path);
    if (!file.is_open()) {
        return values;
    }

    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }
        const auto eqPos = line.find('=');
        if (eqPos == std::string::npos) {
            continue;
        }
        std::string key = trim(line.substr(0, eqPos));
        std::string val = trim(line.substr(eqPos + 1));

        if (val.size() >= 2 &&
            ((val.front() == '"' && val.back() == '"') ||
             (val.front() == '\'' && val.back() == '\''))) {
            val = val.substr(1, val.size() - 2);
        }
        if (!key.empty()) {
            values[key] = val;
        }
    }
    return values;
}

std::string resolveVar(const char* name,
                       const std::unordered_map<std::string, std::string>& fileVars) {
    if (const char* envVal = std::getenv(name); envVal != nullptr && *envVal != '\0') {
        return envVal;
    }
    if (auto it = fileVars.find(name); it != fileVars.end() && !it->second.empty()) {
        return it->second;
    }
    throw std::runtime_error(
        std::string("Missing database configuration variable: ") + name +
        ". Set environment variables or create .env from .env.example.");
}

std::string escapeConnValue(const std::string& value) {
    std::string escaped = "'";
    for (char ch : value) {
        if (ch == '\\' || ch == '\'') {
            escaped.push_back('\\');
        }
        escaped.push_back(ch);
    }
    escaped.push_back('\'');
    return escaped;
}

} // namespace

DbConfig::DbConfig(std::string host,
                   int port,
                   std::string dbName,
                   std::string user,
                   std::string password)
    : host_(std::move(host))
    , port_(port)
    , dbName_(std::move(dbName))
    , user_(std::move(user))
    , password_(std::move(password)) {
    if (host_.empty() || dbName_.empty() || user_.empty()) {
        throw std::invalid_argument("Database host, name and user cannot be empty");
    }
    if (port_ < 1 || port_ > 65535) {
        throw std::invalid_argument("Database port must be in range 1..65535");
    }
}

DbConfig DbConfig::loadFromEnvAndFile(const std::string& envFilePath) {
    const auto fileVars = parseEnvFile(envFilePath);

    const std::string host = resolveVar("DB_HOST", fileVars);
    const std::string portStr = resolveVar("DB_PORT", fileVars);
    const std::string dbName = resolveVar("DB_NAME", fileVars);
    const std::string user = resolveVar("DB_USER", fileVars);
    const std::string password = resolveVar("DB_PASSWORD", fileVars);

    std::size_t pos = 0;
    int port = 0;
    try {
        port = std::stoi(portStr, &pos);
    } catch (...) {
        throw std::runtime_error("Invalid DB_PORT value: " + portStr);
    }
    if (pos != portStr.size()) {
        throw std::runtime_error("Invalid DB_PORT value: " + portStr);
    }

    return DbConfig(host, port, dbName, user, password);
}

std::string DbConfig::connectionString() const {
    std::ostringstream oss;
    oss << "host=" << escapeConnValue(host_)
        << " port=" << port_
        << " dbname=" << escapeConnValue(dbName_)
        << " user=" << escapeConnValue(user_)
        << " password=" << escapeConnValue(password_)
        << " connect_timeout=5";
    return oss.str();
}

} // namespace repository
