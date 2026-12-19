// Owner: Raby Meelar
#include "ui/functions/FinancialsPanel.h"

#include "ui/Theme.h"

using namespace ftxui;

FinancialsPanel::FinancialsPanel(ResearchService& research, MarketDataService& market)
    : research_(research), market_(market) {}

std::string FinancialsPanel::code() const {
    return "FA";
}

void FinancialsPanel::load(const std::string& symbol) {
    symbol_ = symbol;
}

std::string FinancialsPanel::title() const {
    return "FA " + symbol_ + "  Financial analysis";
}

Element FinancialsPanel::render(bool /*focused*/) {
    (void)research_;
    (void)market_;
    return text("FA is coming in phase 7.") | color(theme::muted);
}

bool FinancialsPanel::handleEvent(const Event& /*event*/) {
    return false;
}
