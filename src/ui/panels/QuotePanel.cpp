// Owner: Aman Kazi
#include "ui/panels/QuotePanel.h"

#include "core/MarketDataService.h"
#include "ui/Format.h"
#include "ui/Theme.h"

using namespace ftxui;

QuotePanel::QuotePanel(const MarketDataService& market) : market_(market) {}

void QuotePanel::setSymbol(const std::string& symbol) {
    symbol_ = symbol;
}

std::string QuotePanel::title() const {
    return "Quote";
}

Element QuotePanel::render(bool /*focused*/) {
    if (symbol_.empty()) {
        return text("No symbol selected") | color(theme::muted);
    }
    // Raw pointer: non-owning view into the market's quotes; nullptr means unknown symbol.
    const Quote* q = market_.find(symbol_);
    if (q == nullptr) {
        return text(symbol_ + " is not loaded. Press Enter to load it.") | color(theme::muted);
    }

    const double change = q->last - q->prevClose;
    const Color moveColor = change < 0 ? theme::down : theme::up;
    return vbox({
        hbox({text(q->symbol) | bold, text("  "), text(q->name) | color(theme::muted)}),
        text(""),
        hbox({
            text(format::price(q->last)) | bold,
            text("   "),
            text(format::signedNumber(change)) | color(moveColor),
            text("  "),
            text(format::percent(q->changePct())) | color(moveColor),
        }),
        hbox({text("Previous close  ") | color(theme::muted), text(format::price(q->prevClose))}),
    });
}

bool QuotePanel::handleEvent(const Event& /*event*/) {
    return false;
}
