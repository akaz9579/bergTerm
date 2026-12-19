// Owner: Aman Kazi
#include "ui/functions/HistoryPanel.h"

#include <utility>

#include <ftxui/screen/terminal.hpp>

#include "core/ResearchService.h"
#include "ui/Format.h"
#include "ui/Theme.h"

using namespace ftxui;

namespace {

// The table's columns, right-aligned so the digits line up.
const int kDate = 12;
const int kNumber = 11;
const int kVolume = 10;
// Room each layout needs. Full: every column. Medium: no open, high, low.
// Small (the 70-column minimum leaves 26): month-day date, close and change.
const int kFullWidth = kDate + 4 * kNumber + (kNumber - 2) + kVolume;
const int kMediumWidth = kDate + kNumber + (kNumber - 2) + kVolume;
const int kShortDate = 6;
// The panel is the terminal minus the 40-column left side, its border and padding (see Workspace).
const int kPanelChrome = 40 + 4;

Element cell(const std::string& value, int width) {
    return text(value) | align_right | size(WIDTH, EQUAL, width);
}

}  // namespace

HistoryPanel::HistoryPanel(ResearchService& research, MarketDataService& market)
    : research_(research), market_(market) {}

std::string HistoryPanel::code() const {
    return "HP";
}

void HistoryPanel::load(const std::string& symbol) {
    // Copy first: if priceBars() throws, the old snapshot is still intact.
    std::vector<PriceBar> fresh = research_.priceBars(symbol);
    bars_ = std::move(fresh);
    symbol_ = symbol;
    cursor_ = 0;
}

std::string HistoryPanel::title() const {
    return "HP " + symbol_ + "  Historical prices";
}

Element HistoryPanel::render(bool focused) {
    (void)market_;  // same constructor as every screen; this one does not need prices
    if (bars_.empty()) {
        return text("No price history for " + symbol_) | color(theme::muted);
    }
    if (cursor_ >= bars_.size()) {
        cursor_ = bars_.size() - 1;
    }

    // One summary line over the table: the range covered and its high and low closes.
    std::size_t highest = 0;
    std::size_t lowest = 0;
    for (std::size_t i = 0; i < bars_.size(); ++i) {
        if (bars_[i].close > bars_[highest].close) highest = i;
        if (bars_[i].close < bars_[lowest].close) lowest = i;
    }
    Element summary = paragraph(std::to_string(bars_.size()) + " trading days. Highest close " +
                           format::price(bars_[highest].close) + " on " + bars_[highest].date +
                           ", lowest " + format::price(bars_[lowest].close) + " on " +
                           bars_[lowest].date + ".") |
                      color(theme::muted);

    const int width = Terminal::Size().dimx - kPanelChrome;
    const bool full = width >= kFullWidth;
    const bool small = width < kMediumWidth;
    const int dateWidth = small ? kShortDate : kDate;
    Elements headings = {text("Date") | size(WIDTH, EQUAL, dateWidth)};
    if (full) {
        headings.push_back(cell("Open", kNumber));
        headings.push_back(cell("High", kNumber));
        headings.push_back(cell("Low", kNumber));
    }
    headings.push_back(cell("Close", small ? kNumber - 2 : kNumber));
    headings.push_back(cell("Change", small ? kNumber - 3 : kNumber - 2));
    if (!small) {
        headings.push_back(cell("Volume", kVolume));
    }
    Element header = hbox(std::move(headings)) | color(theme::muted);

    Elements rows;
    for (std::size_t i = 0; i < bars_.size(); ++i) {
        const PriceBar& bar = bars_[i];
        // Newest first, so the day before is the next element.
        Element change = text("");
        if (i + 1 < bars_.size() && bars_[i + 1].close != 0.0) {
            double pct = (bar.close - bars_[i + 1].close) / bars_[i + 1].close * 100.0;
            change = text(format::percent(pct)) | color(pct < 0 ? theme::down : theme::up);
        }
        // YYYY-MM-DD shortened to MM-DD when space is tight.
        const std::string date = small && bar.date.size() == 10 ? bar.date.substr(5) : bar.date;
        Elements cells = {text(date) | size(WIDTH, EQUAL, dateWidth)};
        if (full) {
            cells.push_back(cell(format::price(bar.open), kNumber));
            cells.push_back(cell(format::price(bar.high), kNumber));
            cells.push_back(cell(format::price(bar.low), kNumber));
        }
        cells.push_back(cell(format::price(bar.close), small ? kNumber - 2 : kNumber) | bold);
        cells.push_back(change | align_right | size(WIDTH, EQUAL, small ? kNumber - 3 : kNumber - 2));
        if (!small) {
            cells.push_back(cell(format::compact(static_cast<double>(bar.volume)), kVolume));
        }
        Element row = hbox(std::move(cells));
        if (i == cursor_) {
            // focus keeps the cursor row on screen when the table is taller than the panel.
            row = focused ? (row | inverted | focus) : (row | focus);
        }
        rows.push_back(row);
    }
    return vbox({
        summary,
        text(""),
        header,
        vbox(std::move(rows)) | vscroll_indicator | yframe | flex,
    });
}

bool HistoryPanel::handleEvent(const Event& event) {
    if (bars_.empty()) {
        return false;
    }
    if (event == Event::ArrowDown || event == Event::Character('j')) {
        if (cursor_ + 1 < bars_.size()) ++cursor_;
        return true;
    }
    if (event == Event::ArrowUp || event == Event::Character('k')) {
        if (cursor_ > 0) --cursor_;
        return true;
    }
    return false;
}
