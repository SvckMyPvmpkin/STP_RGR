#include "repository/DbConfig.hpp"
#include "repository/PgCheckRecordRepository.hpp"
#include "repository/PgEndpointRepository.hpp"
#include "repository/PgIncidentRepository.hpp"
#include "service/MonitorService.hpp"
#include "service/MonitorWorker.hpp"
#include "service/TcpHealthChecker.hpp"
#include "ui/MainWindow.hpp"

#include <FL/Fl.H>
#include <FL/fl_ask.H>

#include <exception>

int main(int argc, char** argv) {
    Fl::lock();

    try {
        const repository::DbConfig config = repository::DbConfig::loadFromEnvAndFile(".env");

        repository::PgEndpointRepository endpointRepo(config);
        repository::PgCheckRecordRepository checkRecordRepo(config);
        repository::PgIncidentRepository incidentRepo(config);
        service::TcpHealthChecker healthChecker;

        service::MonitorService monitorService(
            endpointRepo,
            checkRecordRepo,
            incidentRepo,
            healthChecker);

        ui::MainWindow* windowPtr = nullptr;

        service::MonitorWorker worker(
            monitorService,
            [&windowPtr]() {
                if (windowPtr != nullptr) {
                    windowPtr->notifyUpdatedFromWorker();
                }
            },
            [&windowPtr](const std::string& err) {
                if (windowPtr != nullptr) {
                    windowPtr->notifyErrorFromWorker(err);
                }
            });

        ui::MainWindow mainWindow(monitorService, worker);
        windowPtr = &mainWindow;

        mainWindow.loadInitialData();
        worker.start();
        mainWindow.show(argc, argv);

        const int exitCode = Fl::run();
        worker.stop();
        return exitCode;
    } catch (const std::exception& ex) {
        fl_alert("Критическая ошибка запуска приложения:\n%s", ex.what());
        return 1;
    }
}