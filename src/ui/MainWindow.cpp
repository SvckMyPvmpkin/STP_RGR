#include "ui/MainWindow.hpp"

#include <FL/Enumerations.H>
#include <FL/fl_ask.H>

#include <sstream>

namespace ui {

MainWindow::MainWindow() {
    window_ = std::make_unique<Fl_Double_Window>(900, 600, "Service Health Monitor");
    window_->begin();

    addBtn_      = new Fl_Button(10, 10, 110, 30, "Добавить");
    editBtn_     = new Fl_Button(128, 10, 120, 30, "Редактировать");
    deleteBtn_   = new Fl_Button(256, 10, 100, 30, "Удалить");
    toggleBtn_   = new Fl_Button(364, 10, 130, 30, "Пауза / Старт");
    checkNowBtn_ = new Fl_Button(502, 10, 150, 30, "Проверить сейчас");

    addBtn_->callback(onAddClicked, this);
    editBtn_->callback(onEditClicked, this);
    deleteBtn_->callback(onDeleteClicked, this);
    toggleBtn_->callback(onToggleClicked, this);
    checkNowBtn_->callback(onCheckNowClicked, this);

    endpointsBrowser_ = new Fl_Hold_Browser(10, 50, 880, 270);
    endpointsBrowser_->textfont(FL_COURIER);
    endpointsBrowser_->callback(onEndpointSelected, this);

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

    statusBar_ = new Fl_Box(10, 566, 880, 26, "Stage 1 UI Skeleton | PostgreSQL и фоновый поток подключатся на Этапах 2-3");
    statusBar_->box(FL_DOWN_BOX);
    statusBar_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    window_->resizable(endpointsBrowser_);
    window_->end();

    stubItems_.push_back({"Local PostgreSQL", "127.0.0.1", 5432, 10, 3, true});
    stubItems_.push_back({"Test HTTP Server", "127.0.0.1", 8090, 5, 2, true});
    refreshStubList();
}

void MainWindow::show(int argc, char** argv) {
    window_->show(argc, argv);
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

void MainWindow::onEndpointSelected(Fl_Widget* /*widget*/, void* userdata) {
    static_cast<MainWindow*>(userdata)->statusBar_->label("Выбран сервис (режим прототипа UI)");
}

void MainWindow::handleAdd() {
    EndpointDialog dialog("Добавить сервис");
    if (auto data = dialog.run()) {
        stubItems_.push_back(*data);
        refreshStubList();
    }
}

void MainWindow::handleEdit() {
    const int selected = endpointsBrowser_->value();
    if (selected <= 0 || static_cast<std::size_t>(selected) > stubItems_.size()) {
        fl_alert("%s", "Выберите сервис в списке.");
        return;
    }
    const std::size_t idx = static_cast<std::size_t>(selected - 1);
    EndpointDialog dialog("Редактировать сервис", stubItems_[idx]);
    if (auto updated = dialog.run()) {
        stubItems_[idx] = *updated;
        refreshStubList();
    }
}

void MainWindow::handleDelete() {
    const int selected = endpointsBrowser_->value();
    if (selected <= 0 || static_cast<std::size_t>(selected) > stubItems_.size()) {
        fl_alert("%s", "Выберите сервис для удаления.");
        return;
    }
    if (fl_choice("Удалить выбранный сервис?", "Отмена", "Удалить", nullptr) == 1) {
        stubItems_.erase(stubItems_.begin() + (selected - 1));
        refreshStubList();
    }
}

void MainWindow::handleToggle() {
    const int selected = endpointsBrowser_->value();
    if (selected <= 0 || static_cast<std::size_t>(selected) > stubItems_.size()) {
        fl_alert("%s", "Выберите сервис.");
        return;
    }
    auto& item = stubItems_[static_cast<std::size_t>(selected - 1)];
    item.enabled = !item.enabled;
    refreshStubList();
}

void MainWindow::handleCheckNow() {
    statusBar_->label("Кнопка 'Проверить сейчас' (подключится к MonitorService на Этапе 3)");
}

void MainWindow::refreshStubList() {
    endpointsBrowser_->clear();
    for (const auto& item : stubItems_) {
        std::ostringstream oss;
        oss << (item.enabled ? "[ACTIVE] " : "[PAUSED] ")
            << item.name << " (" << item.host << ":" << item.port << ")"
            << " | интервал " << item.intervalSec << "с"
            << " | порог " << item.failureThreshold;
        endpointsBrowser_->add(oss.str().c_str());
    }
    historyBrowser_->clear();
    historyBrowser_->add("Здесь появится история проверок из PostgreSQL...");
    incidentsBrowser_->clear();
    incidentsBrowser_->add("Здесь появятся зафиксированные инциденты...");
}

} // namespace ui