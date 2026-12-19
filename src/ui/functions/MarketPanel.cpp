// Owner: Raby Meelar
#include "ui/functions/MarketPanel.h"

#include <stdexcept>
#include <utility>

#include <ftxui/screen/terminal.hpp>

#include "core/ResearchService.h"
#include "ui/Format.h"
#include "ui/Theme.h"

using namespace ftxui;

namespace {

// Below this terminal width the change column is left out, so names still fit.
const int kWideTerminal = 100;

// One quote row: label, last price, change (wide only) and percent change, coloured by direction.
Element quoteRow(Element label, const Quote& q, bool wide) {
    const double change = q.last - q.prevClose;
    const Color shade = change < 0 ? theme::down : theme::up;
    Elements cells;
    // Elements are shared handles; move the label in instead of copying it.
    cells.push_back(std::move(label) | flex);
    cells.push_back(text(" " + format::price(q.last)) | align_right);
    if (wide) {
        cells.push_back(text(format::signedNumber(change)) | color(shade) | align_right |
                        size(WIDTH, EQUAL, 10));
    }
    cells.push_back(text(format::percent(q.changePct())) | color(shade) | align_right |
                    size(WIDTH, EQUAL, 9));
    return hbox(std::move(cells));
}

}  // namespace

MarketPanel::MarketPanel(ResearchService& research, MarketDataService& /*market*/)
    : research_(research) {}

std::string MarketPanel::code() const {
    return "MKT";
}

void MarketPanel::load(const std::string& /*symbol*/) {
    // Copies, not references into the service's cache: refresh clears that cache.
    // The indices are the heart of the screen: if they fail, this throws and the
    // screen keeps its old data.
    std::vector<Quote> indices = research_.indices();
    // The most active list is extra, so the screen still opens without it.
    std::vector<Quote> active;
    std::string activeError;
    try {
        active = research_.mostActive();
    } catch (const std::runtime_error& e) {
        activeError = e.what();
    }
    indices_ = std::move(indices);
    active_ = std::move(active);
    activeError_ = std::move(activeError);
    cursor_ = 0;
}

std::string MarketPanel::title() const {
    return "MKT  Market overview";
}

Element MarketPanel::render(bool focused) {
    const bool wide = Terminal::Size().dimx >= kWideTerminal;
    std::size_t row = 0;  // counts quote rows across both lists, to find the cursor
    // Lambda: marks the cursor row; focus tells frame which row to keep on screen.
    auto mark = [&](Element line) {
        if (row++ == cursor_) {
            return focused ? (line | inverted | focus) : (line | focus);
        }
        return line;
    };

    Elements rows;
    rows.push_back(text("Indices") | bold);
    for (const Quote& q : indices_) {
        rows.push_back(mark(quoteRow(text(q.name), q, wide)));
    }
    rows.push_back(text(""));
    rows.push_back(text("Most active") | bold);
    if (!activeError_.empty()) {
        rows.push_back(paragraph(activeError_) | color(theme::muted));
    }
    for (const Quote& q : active_) {
        Element label = hbox({text(q.symbol) | size(WIDTH, EQUAL, 6),
                              text(q.name) | color(theme::muted) | flex_shrink});
        rows.push_back(mark(quoteRow(std::move(label), q, wide)));
    }
    // yframe, not frame: scroll up and down only, so rows shrink to the panel width instead of being cut off.
    return vbox(std::move(rows)) | vscroll_indicator | yframe;
}

bool MarketPanel::handleEvent(const Event& event) {
    const std::size_t count = indices_.size() + active_.size();
    if (count == 0) {
        return false;
    }
    if (event == Event::ArrowDown || event == Event::Character('j')) {
        if (cursor_ + 1 < count) {
            ++cursor_;
        }
        return true;
    }
    if (event == Event::ArrowUp || event == Event::Character('k')) {
        if (cursor_ > 0) {
            --cursor_;
        }
        return true;
    }
    return false;
}
