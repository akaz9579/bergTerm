// Owner: Raby Meelar
#include "ui/functions/FinancialsPanel.h"

#include <cmath>
#include <cstdio>
#include <optional>
#include <utility>
#include <vector>

#include <ftxui/screen/terminal.hpp>

#include "core/MarketDataService.h"
#include "core/ResearchService.h"
#include "ui/Format.h"
#include "ui/Theme.h"

using namespace ftxui;

namespace {

// Below this terminal width the panel is narrow, so the table uses a shorter heading.
const int kWideTerminal = 100;

// Shortens a large amount so it fits a narrow column: 391035000000 -> "391.04B".
std::string abbreviate(double value) {
    const double size = std::fabs(value);
    const char* suffix = "";
    double scaled = value;
    if (size >= 1e12) {
        scaled = value / 1e12;
        suffix = "T";
    } else if (size >= 1e9) {
        scaled = value / 1e9;
        suffix = "B";
    } else if (size >= 1e6) {
        scaled = value / 1e6;
        suffix = "M";
    } else if (size >= 1e3) {
        scaled = value / 1e3;
        suffix = "K";
    }
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%.2f%s", scaled, suffix);
    return buffer;
}

// One table cell: the number, or a muted "n/a" when Yahoo did not report it.
Element cell(const std::optional<double>& value, bool shorten) {
    if (!value) {
        return text("n/a") | color(theme::muted);
    }
    // The leading space keeps columns apart when the panel is too narrow for fillers.
    return text(" " + (shorten ? abbreviate(*value) : format::price(*value)));
}

}  // namespace

FinancialsPanel::FinancialsPanel(ResearchService& research, MarketDataService& market)
    : research_(research), market_(market) {}

std::string FinancialsPanel::code() const {
    return "FA";
}

void FinancialsPanel::load(const std::string& symbol) {
    // Copy, not a reference into the service's cache: refresh clears that cache.
    // If this throws, nothing below runs and the screen keeps its old data.
    std::vector<FinancialYear> years = research_.financials(symbol);
    // Raw pointer: non-owning view into the market's quotes; nullptr if it is not loaded.
    const Quote* quote = market_.find(symbol);
    name_ = quote != nullptr ? quote->name : "";
    symbol_ = symbol;
    years_ = std::move(years);
}

std::string FinancialsPanel::title() const {
    return "FA " + symbol_ + "  Financial analysis";
}

Element FinancialsPanel::render(bool /*focused*/) {
    // Lambda: one table row. gridbox gives every row the same column widths, and the
    // fillers between columns share out any spare width, so wide panels spread out.
    auto tableRow = [](Element year, Element revenue, Element income, Element eps) {
        // Elements are shared handles; move them into the row instead of copying.
        return Elements{std::move(year), filler(), std::move(revenue) | align_right, filler(),
                        std::move(income) | align_right, filler(), std::move(eps) | align_right};
    };
    // Lambda: one "label ...... value" row for the summary under the table.
    auto summaryRow = [](const std::string& label, Element value) {
        return hbox({text(label) | color(theme::muted), filler(), text(" "), std::move(value)});
    };

    if (years_.empty()) {
        return text("No financial statements for " + symbol_) | color(theme::muted);
    }

    Elements rows;
    rows.push_back(text((name_.empty() ? symbol_ : name_) + ", annual") | bold);
    rows.push_back(text(""));
    // At the 70 column minimum the panel is 26 wide, too narrow for "Net income".
    const bool wide = Terminal::Size().dimx >= kWideTerminal;
    std::vector<Elements> table;
    table.push_back(tableRow(text("Year") | color(theme::muted), text(" Revenue") | color(theme::muted),
                             text(wide ? " Net income" : " Profit") | color(theme::muted),
                             text(" EPS") | color(theme::muted)));
    for (const FinancialYear& y : years_) {
        table.push_back(tableRow(text(y.year), cell(y.revenue, true), cell(y.netIncome, true),
                                 cell(y.eps, false)));
    }
    rows.push_back(gridbox(std::move(table)));

    // Growth compares the newest year with the one before it; both need a revenue.
    rows.push_back(text(""));
    const FinancialYear& latest = years_.front();
    if (years_.size() > 1 && latest.revenue && years_[1].revenue && *years_[1].revenue != 0.0) {
        double growth = (*latest.revenue - *years_[1].revenue) / std::fabs(*years_[1].revenue) * 100.0;
        rows.push_back(summaryRow("Revenue growth " + latest.year,
                                  text(format::percent(growth)) |
                                      color(growth < 0 ? theme::down : theme::up)));
    }
    if (latest.revenue && latest.netIncome && *latest.revenue != 0.0) {
        double margin = *latest.netIncome / *latest.revenue * 100.0;
        rows.push_back(summaryRow("Net margin " + latest.year, text(format::price(margin) + "%")));
    }
    rows.push_back(text(""));
    rows.push_back(text("Source: Yahoo Finance income statement") | color(theme::muted));
    return vbox(std::move(rows)) | vscroll_indicator | yframe;
}

bool FinancialsPanel::handleEvent(const Event& /*event*/) {
    return false;  // everything fits on one screen, so there is nothing to scroll
}
