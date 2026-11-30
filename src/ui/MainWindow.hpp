#pragma once

#include "service/MonitorService.hpp"
#include "service/MonitorWorker.hpp"
#include "ui/EndpointDialog.hpp"
#include "ui/EndpointTable.hpp"

#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Tabs.H>

#include <memory>
#include <string>

namespace ui {

class MainWindow {
public:
    MainWindow(service::MonitorService& service,
               service::MonitorWorker& worker);

    void loadInitialData();
    void show(int argc, char** argv);

    void notifyUpdatedFromWorker();
    void notifyErrorFromWorker(const std::string& message);

private:
    static void onAddClicked(Fl_Widget* widget, void* userdata);
    static void onEditClicked(Fl_Widget* widget, void* userdata);
    static void onDeleteClicked(Fl_Widget* widget, void* userdata);
    static void onToggleClicked(Fl_Widget* widget, void* userdata);
    static void onCheckNowClicked(Fl_Widget* widget, void* userdata);
    static void onRefreshClicked(Fl_Widget* widget, void* userdata);
    static void onTableSelected(Fl_Widget* widget, void* userdata);
    static void onWindowClose(Fl_Widget* widget, void* userdata);

    static void onAwakeUpdate(void* userdata);
    static void onAwakeError(void* userdata);

    void handleAdd();
    void handleEdit();
    void handleDelete();
    void handleToggle();
    void handleCheckNow();
    void handleClose();

    void refreshAll();
    void refreshDetails();
    void setStatusText(const std::string& text);

    service::MonitorService& service_;
    service::MonitorWorker& worker_;

    std::unique_ptr<Fl_Double_Window> window_;

    Fl_Button* addBtn_ = nullptr;
    Fl_Button* editBtn_ = nullptr;
    Fl_Button* deleteBtn_ = nullptr;
    Fl_Button* toggleBtn_ = nullptr;
    Fl_Button* checkNowBtn_ = nullptr;
    Fl_Button* refreshBtn_ = nullptr;

    EndpointTable* endpointTable_ = nullptr;
    Fl_Tabs* detailsTabs_ = nullptr;
    Fl_Group* historyTab_ = nullptr;
    Fl_Group* incidentsTab_ = nullptr;
    Fl_Hold_Browser* historyBrowser_ = nullptr;
    Fl_Hold_Browser* incidentsBrowser_ = nullptr;
    Fl_Box* statusBar_ = nullptr;

    std::string statusText_;
};

} // namespace ui