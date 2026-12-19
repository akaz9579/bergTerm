// Owner: Raby Meelar
#include "ui/functions/AnalystPanel.h"

#include "ui/Theme.h"

using namespace ftxui;

AnalystPanel::AnalystPanel(ResearchService& research, MarketDataService& market)
    : research_(research), market_(market) {}

std::string AnalystPanel::code() const {
    return "ANR";
}

void AnalystPanel::load(const std::string& symbol) {
    symbol_ = symbol;
}

std::string AnalystPanel::title() const {
    return "ANR " + symbol_ + "  Analyst recommendations";
}

Element AnalystPanel::render(bool /*focused*/) {
    (void)research_;
    (void)market_;
    return text("ANR is coming in phase 7.") | color(theme::muted);
}

bool AnalystPanel::handleEvent(const Event& /*event*/) {
    return false;
}
