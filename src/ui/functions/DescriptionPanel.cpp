// Owner: Aman Kazi
#include "ui/functions/DescriptionPanel.h"

#include <optional>
#include <utility>

#include "core/MarketDataService.h"
#include "core/ResearchService.h"
#include "ui/Format.h"
#include "ui/Theme.h"

using namespace ftxui;

namespace {

// "Label     value" with the labels lined up; a missing value shows as a muted dash.
// The value is a paragraph, so a long one wraps on a narrow terminal instead of being cut.
Element field(const std::string& label, const std::string& value) {
    return hbox({
        text(label) | color(theme::muted) | size(WIDTH, EQUAL, 16),
        value.empty() ? text("-") | color(theme::muted) : paragraph(value) | flex,
    });
}

std::string orEmpty(const std::optional<double>& value, std::string (*show)(double)) {
    return value ? show(*value) : "";
}

std::string plain(double value) {
    return format::price(value);
}

std::string percentPlain(double value) {
    return format::price(value) + "%";
}

}  // namespace

DescriptionPanel::DescriptionPanel(ResearchService& research, MarketDataService& market)
    : research_(research), market_(market) {}

std::string DescriptionPanel::code() const {
    return "DES";
}

void DescriptionPanel::load(const std::string& symbol) {
    // Copy first: if profile() throws, the old snapshot is still intact.
    CompanyProfile fresh = research_.profile(symbol);
    profile_ = std::move(fresh);
    symbol_ = symbol;
    scroll_ = 0.0f;
}

std::string DescriptionPanel::title() const {
    return "DES " + symbol_ + "  Company description";
}

Element DescriptionPanel::render(bool /*focused*/) {
    const CompanyProfile& p = profile_;

    std::string range;
    if (p.week52Low && p.week52High) {
        range = format::price(*p.week52Low) + " to " + format::price(*p.week52High);
        // Raw pointer: non-owning view into the market's quotes, used only in this frame.
        const Quote* q = market_.find(symbol_);
        if (q != nullptr) {
            range += ", now " + format::price(q->last);
        }
    }

    Elements rows = {
        text(p.name.empty() ? symbol_ : p.name) | bold,
        text(""),
        field("Sector", p.sector),
        field("Industry", p.industry),
        field("Country", p.country),
        field("Website", p.website),
        text(""),
        field("Market cap", orEmpty(p.marketCap, format::compact)),
        field("P/E", orEmpty(p.peRatio, plain)),
        field("Forward P/E", orEmpty(p.forwardPe, plain)),
        field("Dividend yield", orEmpty(p.dividendYield, percentPlain)),
        field("Beta", orEmpty(p.beta, plain)),
        field("52-week range", range),
        field("Employees", p.employees ? format::compact(static_cast<double>(*p.employees)) : ""),
    };
    if (!p.summary.empty()) {
        rows.push_back(text(""));
        rows.push_back(paragraph(p.summary));
    }
    // yframe scrolls up and down only, so the summary wraps to the panel width.
    // focusPositionRelative tells it which part to keep on screen, so j and k scroll.
    return vbox(std::move(rows)) | focusPositionRelative(0.0f, scroll_) | vscroll_indicator | yframe;
}

bool DescriptionPanel::handleEvent(const Event& event) {
    if (event == Event::ArrowDown || event == Event::Character('j')) {
        scroll_ = scroll_ + 0.1f > 1.0f ? 1.0f : scroll_ + 0.1f;
        return true;
    }
    if (event == Event::ArrowUp || event == Event::Character('k')) {
        scroll_ = scroll_ - 0.1f < 0.0f ? 0.0f : scroll_ - 0.1f;
        return true;
    }
    return false;
}
