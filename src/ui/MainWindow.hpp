#pragma once

#include "ui/EndpointDialog.hpp"

#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Tabs.H>

#include <memory>
#include <vector>

namespace ui {

class MainWindow {
public:
    MainWindow();

    void show(int argc, char** argv);

private:
    static void onAddClicked(Fl_Widget* widget, void* userdata);
    static void onEditClicked(Fl_Widget* widget, void* userdata);
    static void onDeleteClicked(Fl_Widget* widget, void* userdata);
    static void onToggleClicked(Fl_Widget* widget, void* userdata);
    static void onCheckNowClicked(Fl_Widget* widget, void* userdata);
    static void onEndpointSelected(Fl_Widget* widget, void* userdata);

    void handleAdd();
    void handleEdit();
    void handleDelete();
    void handleToggle();
    void handleCheckNow();
    void refreshStubList();

    std::unique_ptr<Fl_Double_Window> window_;

    Fl_Button* addBtn_ = nullptr;
    Fl_Button* editBtn_ = nullptr;
    Fl_Button* deleteBtn_ = nullptr;
    Fl_Button* toggleBtn_ = nullptr;
    Fl_Button* checkNowBtn_ = nullptr;

    Fl_Hold_Browser* endpointsBrowser_ = nullptr;
    Fl_Tabs* detailsTabs_ = nullptr;
    Fl_Group* historyTab_ = nullptr;
    Fl_Group* incidentsTab_ = nullptr;
    Fl_Hold_Browser* historyBrowser_ = nullptr;
    Fl_Hold_Browser* incidentsBrowser_ = nullptr;
    Fl_Box* statusBar_ = nullptr;

    std::vector<EndpointFormData> stubItems_;
};

} // namespace ui