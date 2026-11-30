#include "ui/EndpointTable.hpp"

#include <FL/Enumerations.H>
#include <FL/fl_draw.H>

#include <array>
#include <sstream>
#include <utility>

namespace ui {

namespace {

constexpr int kColumnCount = 7;

const std::array<const char*, kColumnCount> kHeaders = {
    "ID",
    "Сервис",
    "Адрес",
    "Статус",
    "Пинг",
    "Интервал / Порог",
    "Мониторинг"
};

const std::array<int, kColumnCount> kColWidths = {
    45, 200, 200, 110, 90, 125, 95
};

Fl_Color statusBackground(const domain::Endpoint& ep) {
    if (!ep.isEnabled()) {
        return fl_rgb_color(230, 230, 230);
    }
    switch (ep.status()) {
        case domain::EndpointStatus::Healthy:  return fl_rgb_color(208, 245, 208); // зелёный
        case domain::EndpointStatus::Degraded: return fl_rgb_color(255, 242, 185); // жёлтый
        case domain::EndpointStatus::Down:     return fl_rgb_color(255, 205, 205); // красный
        case domain::EndpointStatus::Unknown:  return fl_rgb_color(235, 238, 245); // нейтральный
    }
    return FL_WHITE;
}

} // namespace

EndpointTable::EndpointTable(int x, int y, int w, int h)
    : Fl_Table_Row(x, y, w, h) {
    cols(kColumnCount);
    col_header(1);
    col_header_height(28);
    col_resize(1);
    row_height_all(26);
    type(SELECT_SINGLE);
    selection_color(fl_rgb_color(214, 232, 252));

    for (int c = 0; c < kColumnCount; ++c) {
        col_width(c, kColWidths[static_cast<std::size_t>(c)]);
    }
    end();
}

void EndpointTable::setEndpoints(std::vector<domain::Endpoint> endpoints) {
    std::optional<int> previouslySelectedId;
    if (auto current = selectedEndpoint()) {
        previouslySelectedId = current->id();
    }

    endpoints_ = std::move(endpoints);
    rows(static_cast<int>(endpoints_.size()));
    select_all_rows(0);

    if (previouslySelectedId.has_value()) {
        for (std::size_t i = 0; i < endpoints_.size(); ++i) {
            if (endpoints_[i].id() == *previouslySelectedId) {
                select_row(static_cast<int>(i), 1);
                break;
            }
        }
    }
    redraw();
}

std::optional<domain::Endpoint> EndpointTable::selectedEndpoint() const {
    for (int r = 0; r < rows(); ++r) {
        if (row_selected(r) != 0 && static_cast<std::size_t>(r) < endpoints_.size()) {
            return endpoints_[static_cast<std::size_t>(r)];
        }
    }
    return std::nullopt;
}

std::string EndpointTable::cellText(int row, int col) const {
    const auto& ep = endpoints_[static_cast<std::size_t>(row)];
    switch (col) {
        case 0: return std::to_string(ep.id());
        case 1: return ep.name();
        case 2: return ep.host() + ":" + std::to_string(ep.port());
        case 3: return ep.isEnabled() ? domain::toString(ep.status()) : "Paused";
        case 4:
            if (ep.lastLatencyMs().has_value()) {
                return std::to_string(*ep.lastLatencyMs()) + " ms";
            }
            return "-";
        case 5: {
            std::ostringstream oss;
            oss << ep.intervalSec() << "s / " << ep.failureThreshold();
            return oss.str();
        }
        case 6: return ep.isEnabled() ? "Вкл" : "Пауза";
        default: return "";
    }
}

void EndpointTable::draw_cell(TableContext context,
                              int row,
                              int col,
                              int x,
                              int y,
                              int w,
                              int h) {
    switch (context) {
        case CONTEXT_STARTPAGE:
            fl_font(FL_HELVETICA, 14);
            return;

        case CONTEXT_COL_HEADER:
            if (col < 0 || col >= kColumnCount) {
                return;
            }
            fl_push_clip(x, y, w, h);
            fl_draw_box(FL_THIN_UP_BOX, x, y, w, h, col_header_color());
            fl_color(FL_BLACK);
            fl_font(FL_HELVETICA_BOLD, 13);
            fl_draw(kHeaders[static_cast<std::size_t>(col)], x + 6, y, w - 12, h, FL_ALIGN_LEFT);
            fl_pop_clip();
            return;

        case CONTEXT_CELL: {
            if (row < 0 || static_cast<std::size_t>(row) >= endpoints_.size()) {
                return;
            }
            const auto& ep = endpoints_[static_cast<std::size_t>(row)];

            Fl_Color bg = (row_selected(row) != 0) ? selection_color() : FL_WHITE;
            if (col == 3) {
                bg = statusBackground(ep);
            }

            fl_push_clip(x, y, w, h);
            fl_color(bg);
            fl_rectf(x, y, w, h);

            fl_color(FL_BLACK);
            fl_font(col == 3 ? FL_HELVETICA_BOLD : FL_HELVETICA, 13);
            const std::string text = cellText(row, col);
            fl_draw(text.c_str(), x + 6, y, w - 12, h, FL_ALIGN_LEFT);

            fl_color(FL_LIGHT2);
            fl_rect(x, y, w, h);
            fl_pop_clip();
            return;
        }

        default:
            return;
    }
}

} // namespace ui