// Owner: Raby Meelar
#include "ui/functions/AnalystPanel.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <optional>
#include <utility>

#include "core/MarketDataService.h"
#include "core/ResearchService.h"
#include "ui/Format.h"
#include "ui/Theme.h"

using namespace ftxui;

namespace {

const int kBarWidth = 20;  // the longest bar, in characters, at a wide enough panel

// Yahoo's key, for example "strong_buy", as people write it: "Strong buy".
std::string readable(std::string key) {
    std::replace(key.begin(), key.end(), '_', ' ');
    if (!key.empty()) {
        key[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(key[0])));
    }
    return key;
}

}  // namespace

AnalystPanel::AnalystPanel(ResearchService& research, MarketDataService& market)
    : research_(research), market_(market) {}

std::string AnalystPanel::code() const {
    return "ANR";
}

void AnalystPanel::load(const std::string& symbol) {
    // Copy, not a reference into the service's cache: refresh clears that cache.
    // If this throws, nothing below runs and the screen keeps its old data.
    AnalystSummary summary = research_.analysts(symbol);
    if (!summary.current) {
        // Raw pointer: non-owning view into the market's quotes; nullptr if it is not loaded.
        const Quote* quote = market_.find(symbol);
        if (quote != nullptr) {
            summary.current = quote->last;  // Yahoo left it out; use the price we already have
        }
    }
    symbol_ = symbol;
    summary_ = std::move(summary);
}

std::string AnalystPanel::title() const {
    return "ANR " + symbol_ + "  Analyst recommendations";
}

Element AnalystPanel::render(bool /*focused*/) {
    const AnalystSummary& s = summary_;
    const int total = s.strongBuy + s.buy + s.hold + s.sell + s.strongSell;
    const int most = std::max({s.strongBuy, s.buy, s.hold, s.sell, s.strongSell, 1});

    // Lambda: one rating row, "Buy        ##########  20", with the bar scaled to the biggest count.
    auto ratingRow = [most](const std::string& label, int count, Color shade) {
        const int length = count * kBarWidth / most;
        return hbox({
            text(label) | color(theme::muted) | size(WIDTH, EQUAL, 12),
            text(std::string(static_cast<std::size_t>(length), '#')) | color(shade) | flex_shrink,
            filler(),
            text(std::to_string(count)) | align_right | size(WIDTH, EQUAL, 4),
        });
    };
    // Lambda: one price row; targets also show their distance from the current price.
    auto targetRow = [&s](const std::string& label, const std::optional<double>& price, bool isTarget) {
        Element upside = text("");
        if (isTarget && price && s.current && *s.current != 0.0) {
            double pct = (*price - *s.current) / *s.current * 100.0;
            upside = text(format::percent(pct)) | color(pct < 0 ? theme::down : theme::up);
        }
        return hbox({
            text(label) | color(theme::muted) | size(WIDTH, EQUAL, 9),
            filler(),
            price ? text(format::price(*price)) : text("n/a") | color(theme::muted),
            std::move(upside) | align_right | size(WIDTH, EQUAL, 9),
        });
    };

    Elements rows;
    rows.push_back(hbox({text("Consensus") | color(theme::muted), filler(),
                         text(s.recommendation.empty() ? "n/a" : readable(s.recommendation)) | bold}));
    rows.push_back(hbox({text("Analysts") | color(theme::muted), filler(), text(std::to_string(total))}));
    rows.push_back(text(""));
    rows.push_back(ratingRow("Strong buy", s.strongBuy, theme::up));
    rows.push_back(ratingRow("Buy", s.buy, theme::up));
    rows.push_back(ratingRow("Hold", s.hold, theme::muted));
    rows.push_back(ratingRow("Sell", s.sell, theme::down));
    rows.push_back(ratingRow("Strong sell", s.strongSell, theme::down));
    rows.push_back(text(""));
    rows.push_back(hbox({text("Price target") | color(theme::muted), filler(),
                         text("vs current") | color(theme::muted)}));
    rows.push_back(targetRow("Current", s.current, false));
    rows.push_back(targetRow("Mean", s.targetMean, true));
    rows.push_back(targetRow("High", s.targetHigh, true));
    rows.push_back(targetRow("Low", s.targetLow, true));
    return vbox(std::move(rows)) | vscroll_indicator | yframe;
}

bool AnalystPanel::handleEvent(const Event& /*event*/) {
    return false;  // everything fits on one screen, so there is nothing to scroll
}
