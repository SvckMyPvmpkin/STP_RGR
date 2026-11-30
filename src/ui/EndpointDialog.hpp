#pragma once

#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Int_Input.H>

#include <memory>
#include <optional>
#include <string>

namespace ui {

struct EndpointFormData {
    std::string name;
    std::string host;
    int port = 80;
    int intervalSec = 10;
    int failureThreshold = 3;
    bool enabled = true;
};

class EndpointDialog {
public:
    explicit EndpointDialog(const std::string& title,
                            std::optional<EndpointFormData> initial = std::nullopt);

    std::optional<EndpointFormData> run();

private:
    static void onSaveClicked(Fl_Widget* widget, void* userdata);
    static void onCancelClicked(Fl_Widget* widget, void* userdata);

    void handleSave();
    void handleCancel();

    std::unique_ptr<Fl_Double_Window> window_;
    Fl_Input* nameInput_ = nullptr;
    Fl_Input* hostInput_ = nullptr;
    Fl_Int_Input* portInput_ = nullptr;
    Fl_Int_Input* intervalInput_ = nullptr;
    Fl_Int_Input* thresholdInput_ = nullptr;
    Fl_Check_Button* enabledCheck_ = nullptr;
    Fl_Button* saveBtn_ = nullptr;
    Fl_Button* cancelBtn_ = nullptr;

    bool accepted_ = false;
    EndpointFormData result_;
};

} // namespace ui