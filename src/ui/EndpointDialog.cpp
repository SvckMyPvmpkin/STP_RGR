#include "ui/EndpointDialog.hpp"

#include <FL/Fl.H>
#include <FL/fl_ask.H>

#include <algorithm>
#include <cctype>
#include <stdexcept>

namespace ui {

namespace {

std::string trim(std::string s) {
    auto notSpace = [](unsigned char ch) { return std::isspace(ch) == 0; };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
    s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
    return s;
}

bool isBlank(const std::string& s) {
    return std::all_of(s.begin(), s.end(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
    });
}

bool containsWhitespace(const std::string& s) {
    return std::any_of(s.begin(), s.end(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
    });
}

int parseIntStrict(const char* raw, const char* fieldName) {
    const std::string text = (raw != nullptr) ? raw : "";
    if (isBlank(text)) {
        throw std::invalid_argument(std::string("Поле '") + fieldName + "' не должно быть пустым.");
    }
    std::size_t pos = 0;
    int value = 0;
    try {
        value = std::stoi(text, &pos);
    } catch (...) {
        throw std::invalid_argument(std::string("Некорректное число в поле '") + fieldName + "'.");
    }
    if (pos != text.size()) {
        throw std::invalid_argument(std::string("Лишние символы в поле '") + fieldName + "'.");
    }
    return value;
}

} // namespace

EndpointDialog::EndpointDialog(const std::string& title,
                               std::optional<EndpointFormData> initial) {
    window_ = std::make_unique<Fl_Double_Window>(420, 290, title.c_str());
    window_->set_modal();
    window_->begin();

    nameInput_      = new Fl_Input(160, 20, 235, 28, "Название:");
    hostInput_      = new Fl_Input(160, 58, 235, 28, "Хост (IP/домен):");
    portInput_      = new Fl_Int_Input(160, 96, 110, 28, "Порт (1..65535):");
    intervalInput_  = new Fl_Int_Input(160, 134, 110, 28, "Интервал (сек):");
    thresholdInput_ = new Fl_Int_Input(160, 172, 110, 28, "Порог сбоев:");
    enabledCheck_   = new Fl_Check_Button(160, 208, 220, 25, "Мониторинг включён");

    saveBtn_   = new Fl_Button(205, 245, 90, 30, "Сохранить");
    cancelBtn_ = new Fl_Button(305, 245, 90, 30, "Отмена");

    saveBtn_->callback(onSaveClicked, this);
    cancelBtn_->callback(onCancelClicked, this);

    const EndpointFormData defaults = initial.value_or(EndpointFormData{});
    nameInput_->value(defaults.name.c_str());
    hostInput_->value(defaults.host.c_str());
    portInput_->value(std::to_string(defaults.port).c_str());
    intervalInput_->value(std::to_string(defaults.intervalSec).c_str());
    thresholdInput_->value(std::to_string(defaults.failureThreshold).c_str());
    enabledCheck_->value(defaults.enabled ? 1 : 0);

    window_->end();
}

std::optional<EndpointFormData> EndpointDialog::run() {
    accepted_ = false;
    window_->show();
    while (window_->shown()) {
        Fl::wait();
    }
    if (!accepted_) {
        return std::nullopt;
    }
    return result_;
}

void EndpointDialog::onSaveClicked(Fl_Widget* /*widget*/, void* userdata) {
    static_cast<EndpointDialog*>(userdata)->handleSave();
}

void EndpointDialog::onCancelClicked(Fl_Widget* /*widget*/, void* userdata) {
    static_cast<EndpointDialog*>(userdata)->handleCancel();
}

void EndpointDialog::handleSave() {
    try {
        EndpointFormData data;
        data.name = trim(nameInput_->value() ? nameInput_->value() : "");
        data.host = trim(hostInput_->value() ? hostInput_->value() : "");

        if (isBlank(data.name)) {
            throw std::invalid_argument("Введите название сервиса.");
        }
        if (data.name.size() > 120) {
            throw std::invalid_argument("Название сервиса не должно превышать 120 символов.");
        }
        if (isBlank(data.host) || containsWhitespace(data.host)) {
            throw std::invalid_argument("Хост не должен быть пустым или содержать пробелы.");
        }
        if (data.host.size() > 255) {
            throw std::invalid_argument("Хост не должен превышать 255 символов.");
        }

        data.port = parseIntStrict(portInput_->value(), "Порт");
        if (data.port < 1 || data.port > 65535) {
            throw std::invalid_argument("Порт должен быть в диапазоне 1..65535.");
        }

        data.intervalSec = parseIntStrict(intervalInput_->value(), "Интервал");
        if (data.intervalSec <= 0) {
            throw std::invalid_argument("Интервал должен быть больше 0.");
        }

        data.failureThreshold = parseIntStrict(thresholdInput_->value(), "Порог сбоев");
        if (data.failureThreshold <= 0) {
            throw std::invalid_argument("Порог сбоев должен быть больше 0.");
        }

        data.enabled = (enabledCheck_->value() != 0);
        result_ = std::move(data);
        accepted_ = true;
        window_->hide();
    } catch (const std::exception& ex) {
        fl_alert("%s", ex.what());
    }
}

void EndpointDialog::handleCancel() {
    accepted_ = false;
    window_->hide();
}

} // namespace ui