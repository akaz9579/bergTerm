// Owner: Aman Kazi
#include "ui/functions/DescriptionPanel.h"

#include "ui/Theme.h"

using namespace ftxui;

DescriptionPanel::DescriptionPanel(ResearchService& research, MarketDataService& market)
    : research_(research), market_(market) {}

std::string DescriptionPanel::code() const {
    return "DES";
}

void DescriptionPanel::load(const std::string& symbol) {
    symbol_ = symbol;
}

std::string DescriptionPanel::title() const {
    return "DES " + symbol_ + "  Company description";
}

Element DescriptionPanel::render(bool /*focused*/) {
    (void)research_;
    (void)market_;
    return text("DES is coming in phase 6.") | color(theme::muted);
}

bool DescriptionPanel::handleEvent(const Event& /*event*/) {
    return false;
}
