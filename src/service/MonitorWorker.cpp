#include "service/MonitorWorker.hpp"

#include <chrono>
#include <exception>
#include <utility>

namespace service {

MonitorWorker::MonitorWorker(MonitorService& service,
                             UpdateCallback onUpdated,
                             ErrorCallback onError)
    : service_(service)
    , onUpdated_(std::move(onUpdated))
    , onError_(std::move(onError)) {}

MonitorWorker::~MonitorWorker() {
    stop();
}

void MonitorWorker::start() {
    std::lock_guard<std::mutex> lock(stateMutex_);
    if (running_) {
        return;
    }
    running_ = true;
    wakeRequested_ = false;
    workerThread_ = std::thread(&MonitorWorker::runLoop, this);
}

void MonitorWorker::stop() {
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        if (!running_ && !workerThread_.joinable()) {
            return;
        }
        running_ = false;
    }
    cv_.notify_all();
    if (workerThread_.joinable()) {
        workerThread_.join();
    }
}

void MonitorWorker::wakeUp() {
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        wakeRequested_ = true;
    }
    cv_.notify_one();
}

bool MonitorWorker::isRunning() const {
    std::lock_guard<std::mutex> lock(stateMutex_);
    return running_;
}

void MonitorWorker::runLoop() {
    while (true) {
        {
            std::lock_guard<std::mutex> lock(stateMutex_);
            if (!running_) {
                break;
            }
            wakeRequested_ = false;
        }

        try {
            if (service_.runDueChecks() && onUpdated_) {
                onUpdated_();
            }
        } catch (const std::exception& ex) {
            if (onError_) {
                onError_(ex.what());
            }
        }

        std::unique_lock<std::mutex> lock(stateMutex_);
        cv_.wait_for(lock, std::chrono::milliseconds(500), [this]() {
            return !running_ || wakeRequested_;
        });
    }
}

} // namespace service