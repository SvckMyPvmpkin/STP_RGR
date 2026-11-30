#pragma once

#include "service/MonitorService.hpp"

#include <condition_variable>
#include <functional>
#include <mutex>
#include <string>
#include <thread>

namespace service {

class MonitorWorker {
public:
    using UpdateCallback = std::function<void()>;
    using ErrorCallback = std::function<void(const std::string&)>;

    MonitorWorker(MonitorService& service,
                  UpdateCallback onUpdated = {},
                  ErrorCallback onError = {});
    ~MonitorWorker();

    MonitorWorker(const MonitorWorker&) = delete;
    MonitorWorker& operator=(const MonitorWorker&) = delete;

    void start();
    void stop();
    void wakeUp();

    bool isRunning() const;

private:
    void runLoop();

    MonitorService& service_;
    UpdateCallback onUpdated_;
    ErrorCallback onError_;

    mutable std::mutex stateMutex_;
    std::condition_variable cv_;
    bool running_ = false;
    bool wakeRequested_ = false;
    std::thread workerThread_;
};

} // namespace service