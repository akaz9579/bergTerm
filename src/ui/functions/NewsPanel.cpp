// Owner: Aman Kazi
#include "ui/functions/NewsPanel.h"

#include "ui/Theme.h"

using namespace ftxui;

NewsPanel::NewsPanel(ResearchService& research, MarketDataService& market)
    : research_(research), market_(market) {}

std::string NewsPanel::code() const {
    return "CN";
}

void NewsPanel::load(const std::string& symbol) {
    symbol_ = symbol;
}

std::string NewsPanel::title() const {
    return "CN " + symbol_ + "  Company news";
}

Element NewsPanel::render(bool /*focused*/) {
    (void)research_;
    (void)market_;
    return text("CN is coming in phase 6.") | color(theme::muted);
}

bool NewsPanel::handleEvent(const Event& /*event*/) {
    return false;
}
