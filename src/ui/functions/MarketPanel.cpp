// Owner: Raby Meelar
#include "ui/functions/MarketPanel.h"

#include "ui/Theme.h"

using namespace ftxui;

MarketPanel::MarketPanel(ResearchService& research, MarketDataService& market)
    : research_(research), market_(market) {}

std::string MarketPanel::code() const {
    return "MKT";
}

void MarketPanel::load(const std::string& symbol) {
    symbol_ = symbol;
}

std::string MarketPanel::title() const {
    return "MKT " + symbol_ + "  Market overview";
}

Element MarketPanel::render(bool /*focused*/) {
    (void)research_;
    (void)market_;
    return text("MKT is coming in phase 7.") | color(theme::muted);
}

bool MarketPanel::handleEvent(const Event& /*event*/) {
    return false;
}
