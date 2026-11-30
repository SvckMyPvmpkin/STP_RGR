#include "service/TcpHealthChecker.hpp"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <string>

namespace service {

namespace {

struct AddrInfoGuard {
    addrinfo* ptr = nullptr;
    ~AddrInfoGuard() {
        if (ptr != nullptr) {
            ::freeaddrinfo(ptr);
        }
    }
};

struct SocketGuard {
    int fd = -1;
    ~SocketGuard() {
        if (fd >= 0) {
            ::close(fd);
        }
    }
};

domain::CheckOutcome tryConnectSingle(const addrinfo* addr, int timeoutMs) {
    const auto startedAt = std::chrono::steady_clock::now();

    SocketGuard sock{::socket(addr->ai_family, addr->ai_socktype, addr->ai_protocol)};
    if (sock.fd < 0) {
        return {false, 0, std::string("Socket error: ") + std::strerror(errno)};
    }

    const int flags = ::fcntl(sock.fd, F_GETFL, 0);
    if (flags < 0 || ::fcntl(sock.fd, F_SETFL, flags | O_NONBLOCK) < 0) {
        return {false, 0, std::string("fcntl error: ") + std::strerror(errno)};
    }

    const int connRes = ::connect(sock.fd, addr->ai_addr, addr->ai_addrlen);
    if (connRes == 0) {
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - startedAt).count();
        return {true, static_cast<int>(std::max<long long>(0, elapsed)), ""};
    }

    if (errno != EINPROGRESS) {
        return {false, 0, std::strerror(errno)};
    }

    pollfd pfd{};
    pfd.fd = sock.fd;
    pfd.events = POLLOUT;

    const int pollRes = ::poll(&pfd, 1, timeoutMs);
    if (pollRes == 0) {
        return {false, 0, "Connection timed out"};
    }
    if (pollRes < 0) {
        return {false, 0, std::string("poll error: ") + std::strerror(errno)};
    }

    int soError = 0;
    socklen_t optLen = sizeof(soError);
    if (::getsockopt(sock.fd, SOL_SOCKET, SO_ERROR, &soError, &optLen) < 0) {
        return {false, 0, std::string("getsockopt error: ") + std::strerror(errno)};
    }
    if (soError != 0) {
        return {false, 0, std::strerror(soError)};
    }

    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - startedAt).count();
    return {true, static_cast<int>(std::max<long long>(0, elapsed)), ""};
}

} // namespace

domain::CheckOutcome TcpHealthChecker::check(const std::string& host,
                                             int port,
                                             int timeoutMs) {
    if (host.empty() || port < 1 || port > 65535) {
        return {false, 0, "Invalid host or port"};
    }

    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    AddrInfoGuard resolved;
    const std::string portStr = std::to_string(port);
    const int gaiStatus = ::getaddrinfo(host.c_str(), portStr.c_str(), &hints, &resolved.ptr);
    if (gaiStatus != 0) {
        return {false, 0, std::string("DNS error: ") + ::gai_strerror(gaiStatus)};
    }

    const int effectiveTimeout = (timeoutMs > 0) ? timeoutMs : 2000;
    std::string lastError = "Unable to connect";

    for (const addrinfo* p = resolved.ptr; p != nullptr; p = p->ai_next) {
        const domain::CheckOutcome outcome = tryConnectSingle(p, effectiveTimeout);
        if (outcome.success) {
            return outcome;
        }
        lastError = outcome.errorMessage;
    }

    return {false, 0, lastError};
}

} // namespace service
