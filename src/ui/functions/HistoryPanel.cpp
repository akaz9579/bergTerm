// Owner: Aman Kazi
#include "ui/functions/HistoryPanel.h"

#include "ui/Theme.h"

using namespace ftxui;

HistoryPanel::HistoryPanel(ResearchService& research, MarketDataService& market)
    : research_(research), market_(market) {}

std::string HistoryPanel::code() const {
    return "HP";
}

void HistoryPanel::load(const std::string& symbol) {
    symbol_ = symbol;
}

std::string HistoryPanel::title() const {
    return "HP " + symbol_ + "  Historical prices";
}

Element HistoryPanel::render(bool /*focused*/) {
    (void)research_;
    (void)market_;
    return text("HP is coming in phase 6.") | color(theme::muted);
}

bool HistoryPanel::handleEvent(const Event& /*event*/) {
    return false;
}
