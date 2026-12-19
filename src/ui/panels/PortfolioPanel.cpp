// Owner: Aman Kazi
#include "ui/panels/PortfolioPanel.h"

#include <utility>

#include "core/MarketDataService.h"
#include "core/PortfolioManager.h"
#include "ui/Format.h"
#include "ui/Theme.h"

using namespace ftxui;

PortfolioPanel::PortfolioPanel(PortfolioManager& portfolio, const MarketDataService& market)
    : portfolio_(portfolio), market_(market) {
    refresh();
    portfolio_.addObserver(this);
}

PortfolioPanel::~PortfolioPanel() {
    portfolio_.removeObserver(this);
}

void PortfolioPanel::onPortfolioChanged() {
    refresh();  // Observer pattern: the portfolio tells us it changed, so take a new snapshot
}

void PortfolioPanel::refresh() {
    cash_ = portfolio_.cash();
    total_ = portfolio_.totalValue(market_);
    positions_ = portfolio_.positions();
}

std::string PortfolioPanel::title() const {
    return "Portfolio";
}

Element PortfolioPanel::render(bool /*focused*/) {
    // Lambda: one "label ...... value" row, so the rows line up.
    auto summaryRow = [](const std::string& label, const std::string& value) {
        return hbox({text(label) | color(theme::muted), filler(), text(value)});
    };
    // Lambda: one position row with fixed-width columns.
    auto positionRow = [](Element symbol, Element qty, Element value, Element gain) {
        return hbox({
            // Elements are shared handles; move them into the row instead of copying.
            std::move(symbol) | size(WIDTH, EQUAL, 7),
            std::move(qty) | align_right | size(WIDTH, EQUAL, 6),
            std::move(value) | align_right | flex,
            std::move(gain) | align_right | size(WIDTH, EQUAL, 9),
        });
    };

    Elements rows = {
        summaryRow("Cash", format::price(cash_)),
        summaryRow("Total value", format::price(total_)),
        text(""),
    };
    if (positions_.empty()) {
        rows.push_back(text("No positions yet. Try buy AAPL 10") | color(theme::muted));
        return vbox(std::move(rows));
    }

    rows.push_back(positionRow(text("Symbol"), text("Qty"), text("Value"), text("Gain")) | color(theme::muted));
    for (const Position& p : positions_) {
        // Raw pointer: non-owning view into the market's quotes; nullptr if the symbol is unknown.
        const Quote* q = market_.find(p.symbol);
        double last = q != nullptr ? q->last : p.avgCost;
        double gainPct = p.avgCost > 0 ? (last - p.avgCost) / p.avgCost * 100.0 : 0.0;
        rows.push_back(positionRow(
            text(p.symbol), text(std::to_string(p.quantity)), text(format::price(p.quantity * last)),
            text(format::percent(gainPct)) | color(gainPct < 0 ? theme::down : theme::up)));
    }
    return vbox(std::move(rows)) | vscroll_indicator | frame;
}

bool PortfolioPanel::handleEvent(const Event& /*event*/) {
    return false;
}
