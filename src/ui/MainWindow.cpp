#include "ui/MainWindow.hpp"

#include <FL/Enumerations.H>
#include <FL/Fl.H>
#include <FL/fl_ask.H>

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace ui {

namespace {

struct WorkerErrorPayload {
    MainWindow* window = nullptr;
    std::string message;
};

std::string formatTimePoint(std::chrono::system_clock::time_point tp) {
    const std::time_t tt = std::chrono::system_clock::to_time_t(tp);
    std::tm tm{};
    localtime_r(&tt, &tm);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

} // namespace

MainWindow::MainWindow(service::MonitorService& service,
                       service::MonitorWorker& worker)
    : service_(service)
    , worker_(worker) {
    window_ = std::make_unique<Fl_Double_Window>(900, 600, "Service Health Monitor");
    window_->callback(onWindowClose, this);
    window_->begin();

    addBtn_      = new Fl_Button(10, 10, 110, 30, "Добавить");
    editBtn_     = new Fl_Button(128, 10, 120, 30, "Редактировать");
    deleteBtn_   = new Fl_Button(256, 10, 100, 30, "Удалить");
    toggleBtn_   = new Fl_Button(364, 10, 130, 30, "Пауза / Старт");
    checkNowBtn_ = new Fl_Button(502, 10, 150, 30, "Проверить сейчас");
    refreshBtn_  = new Fl_Button(660, 10, 110, 30, "Обновить");

    addBtn_->callback(onAddClicked, this);
    editBtn_->callback(onEditClicked, this);
    deleteBtn_->callback(onDeleteClicked, this);
    toggleBtn_->callback(onToggleClicked, this);
    checkNowBtn_->callback(onCheckNowClicked, this);
    refreshBtn_->callback(onRefreshClicked, this);

    endpointTable_ = new EndpointTable(10, 50, 880, 270);
    endpointTable_->callback(onTableSelected, this);
    endpointTable_->when(FL_WHEN_RELEASE | FL_WHEN_CHANGED);

    detailsTabs_ = new Fl_Tabs(10, 330, 880, 230);
    detailsTabs_->begin();

    historyTab_ = new Fl_Group(10, 355, 880, 205, "История проверок");
    historyTab_->begin();
    historyBrowser_ = new Fl_Hold_Browser(16, 362, 868, 192);
    historyBrowser_->textfont(FL_COURIER);
    historyTab_->end();

    incidentsTab_ = new Fl_Group(10, 355, 880, 205, "Инциденты");
    incidentsTab_->begin();
    incidentsBrowser_ = new Fl_Hold_Browser(16, 362, 868, 192);
    incidentsBrowser_->textfont(FL_COURIER);
    incidentsTab_->end();

    detailsTabs_->end();

    statusBar_ = new Fl_Box(10, 566, 880, 26);
    statusBar_->box(FL_DOWN_BOX);
    statusBar_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    setStatusText("PostgreSQL: подключено | Фоновый мониторинг запущен");

    window_->resizable(endpointTable_);
    window_->end();
}

void MainWindow::loadInitialData() {
    endpointTable_->setEndpoints(service_.listEndpoints());
    refreshDetails();
}

void MainWindow::show(int argc, char** argv) {
    window_->show(argc, argv);
}

void MainWindow::notifyUpdatedFromWorker() {
    Fl::awake(onAwakeUpdate, this);
}

void MainWindow::notifyErrorFromWorker(const std::string& message) {
    auto* payload = new WorkerErrorPayload{this, message};
    Fl::awake(onAwakeError, payload);
}

void MainWindow::onAwakeUpdate(void* userdata) {
    auto* self = static_cast<MainWindow*>(userdata);
    self->refreshAll();
    self->setStatusText("Обновлено фоновым мониторингом: " +
                        formatTimePoint(std::chrono::system_clock::now()));
}

void MainWindow::onAwakeError(void* userdata) {
    std::unique_ptr<WorkerErrorPayload> payload(
        static_cast<WorkerErrorPayload*>(userdata));
    if (payload && payload->window != nullptr) {
        payload->window->setStatusText("Ошибка фонового мониторинга: " + payload->message);
    }
}

void MainWindow::onAddClicked(Fl_Widget* /*widget*/, void* userdata) {
    static_cast<MainWindow*>(userdata)->handleAdd();
}

void MainWindow::onEditClicked(Fl_Widget* /*widget*/, void* userdata) {
    static_cast<MainWindow*>(userdata)->handleEdit();
}

void MainWindow::onDeleteClicked(Fl_Widget* /*widget*/, void* userdata) {
    static_cast<MainWindow*>(userdata)->handleDelete();
}

void MainWindow::onToggleClicked(Fl_Widget* /*widget*/, void* userdata) {
    static_cast<MainWindow*>(userdata)->handleToggle();
}

void MainWindow::onCheckNowClicked(Fl_Widget* /*widget*/, void* userdata) {
    static_cast<MainWindow*>(userdata)->handleCheckNow();
}

void MainWindow::onRefreshClicked(Fl_Widget* /*widget*/, void* userdata) {
    static_cast<MainWindow*>(userdata)->refreshAll();
}

void MainWindow::onTableSelected(Fl_Widget* /*widget*/, void* userdata) {
    static_cast<MainWindow*>(userdata)->refreshDetails();
}

void MainWindow::onWindowClose(Fl_Widget* /*widget*/, void* userdata) {
    static_cast<MainWindow*>(userdata)->handleClose();
}

void MainWindow::handleAdd() {
    EndpointDialog dialog("Добавить сервис");
    auto data = dialog.run();
    if (!data.has_value()) {
        return;
    }

    try {
        service_.addEndpoint(data->name,
                             data->host,
                             data->port,
                             data->intervalSec,
                             data->failureThreshold,
                             data->enabled);
        worker_.wakeUp();
        refreshAll();
        setStatusText("Добавлен сервис: " + data->name);
    } catch (const std::exception& ex) {
        fl_alert("Не удалось добавить сервис:\n%s", ex.what());
    }
}

void MainWindow::handleEdit() {
    auto selected = endpointTable_->selectedEndpoint();
    if (!selected.has_value()) {
        fl_alert("%s", "Выберите сервис в таблице.");
        return;
    }

    EndpointFormData initial;
    initial.name = selected->name();
    initial.host = selected->host();
    initial.port = selected->port();
    initial.intervalSec = selected->intervalSec();
    initial.failureThreshold = selected->failureThreshold();
    initial.enabled = selected->isEnabled();

    EndpointDialog dialog("Редактировать сервис", initial);
    auto updated = dialog.run();
    if (!updated.has_value()) {
        return;
    }

    try {
        service_.updateEndpoint(selected->id(),
                                updated->name,
                                updated->host,
                                updated->port,
                                updated->intervalSec,
                                updated->failureThreshold,
                                updated->enabled);
        worker_.wakeUp();
        refreshAll();
        setStatusText("Обновлён сервис: " + updated->name);
    } catch (const std::exception& ex) {
        fl_alert("Не удалось обновить сервис:\n%s", ex.what());
    }
}

void MainWindow::handleDelete() {
    auto selected = endpointTable_->selectedEndpoint();
    if (!selected.has_value()) {
        fl_alert("%s", "Выберите сервис для удаления.");
        return;
    }

    if (fl_choice("Удалить сервис '%s' и всю его историю?",
                  "Отмена", "Удалить", nullptr, selected->name().c_str()) != 1) {
        return;
    }

    try {
        service_.deleteEndpoint(selected->id());
        refreshAll();
        setStatusText("Удалён сервис: " + selected->name());
    } catch (const std::exception& ex) {
        fl_alert("Не удалось удалить сервис:\n%s", ex.what());
    }
}

void MainWindow::handleToggle() {
    auto selected = endpointTable_->selectedEndpoint();
    if (!selected.has_value()) {
        fl_alert("%s", "Выберите сервис в таблице.");
        return;
    }

    try {
        const bool nextState = !selected->isEnabled();
        service_.setEndpointEnabled(selected->id(), nextState);
        if (nextState) {
            worker_.wakeUp();
        }
        refreshAll();
        setStatusText(nextState ? "Мониторинг возобновлён" : "Мониторинг приостановлен");
    } catch (const std::exception& ex) {
        fl_alert("Не удалось изменить состояние:\n%s", ex.what());
    }
}

void MainWindow::handleCheckNow() {
    auto selected = endpointTable_->selectedEndpoint();
    if (!selected.has_value()) {
        fl_alert("%s", "Выберите сервис для проверки.");
        return;
    }

    try {
        setStatusText("Выполняется проверка " + selected->host() + "...");
        Fl::check();
        service_.checkEndpointNow(selected->id());
        refreshAll();
        setStatusText("Проверка завершена: " + selected->name());
    } catch (const std::exception& ex) {
        fl_alert("Ошибка при проверке сервиса:\n%s", ex.what());
    }
}

void MainWindow::handleClose() {
    worker_.stop();
    window_->hide();
}

void MainWindow::refreshAll() {
    try {
        endpointTable_->setEndpoints(service_.listEndpoints());
        refreshDetails();
    } catch (const std::exception& ex) {
        setStatusText(std::string("Ошибка БД: ") + ex.what());
    }
}

void MainWindow::refreshDetails() {
    historyBrowser_->clear();
    incidentsBrowser_->clear();

    auto selected = endpointTable_->selectedEndpoint();
    if (!selected.has_value()) {
        historyBrowser_->add("Выберите сервис в таблице выше, чтобы увидеть историю проверок.");
        incidentsBrowser_->add("Выберите сервис в таблице выше, чтобы увидеть инциденты.");
        return;
    }

    try {
        const auto checks = service_.getRecentChecks(selected->id(), 50);
        if (checks.empty()) {
            historyBrowser_->add("Проверок пока нет.");
        } else {
            for (const auto& rec : checks) {
                std::ostringstream oss;
                oss << formatTimePoint(rec.checkedAt())
                    << " | " << (rec.isSuccess() ? "OK  " : "FAIL")
                    << " | " << std::setw(4) << rec.latencyMs() << " ms";
                if (!rec.errorMessage().empty()) {
                    oss << " | " << rec.errorMessage();
                }
                historyBrowser_->add(oss.str().c_str());
            }
        }

        const auto incidents = service_.getIncidents(selected->id(), 50);
        if (incidents.empty()) {
            incidentsBrowser_->add("Инцидентов не зафиксировано.");
        } else {
            for (const auto& inc : incidents) {
                std::ostringstream oss;
                oss << (inc.isOpen() ? "[OPEN]   " : "[CLOSED] ")
                    << "Начало: " << formatTimePoint(inc.startedAt());
                if (inc.resolvedAt().has_value()) {
                    oss << " | Конец: " << formatTimePoint(*inc.resolvedAt());
                }
                oss << " | Длительность: " << inc.duration().count() << "s"
                    << " | " << inc.summary();
                incidentsBrowser_->add(oss.str().c_str());
            }
        }
    } catch (const std::exception& ex) {
        setStatusText(std::string("Ошибка загрузки деталей: ") + ex.what());
    }
}

void MainWindow::setStatusText(const std::string& text) {
    statusText_ = text;
    if (statusBar_ != nullptr) {
        statusBar_->label(statusText_.c_str());
    }
}

} // namespace ui