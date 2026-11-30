#pragma once

#include "domain/Endpoint.hpp"

#include <FL/Fl_Table_Row.H>

#include <optional>
#include <vector>

namespace ui {

class EndpointTable final : public Fl_Table_Row {
public:
    EndpointTable(int x, int y, int w, int h);

    void setEndpoints(std::vector<domain::Endpoint> endpoints);
    std::optional<domain::Endpoint> selectedEndpoint() const;

protected:
    void draw_cell(TableContext context,
                   int row,
                   int col,
                   int x,
                   int y,
                   int w,
                   int h) override;

private:
    std::string cellText(int row, int col) const;

    std::vector<domain::Endpoint> endpoints_;
};

} // namespace ui