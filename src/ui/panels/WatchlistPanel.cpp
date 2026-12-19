// Owner: Aman Kazi
#include "ui/panels/WatchlistPanel.h"

#include <utility>

#include "core/MarketDataService.h"
#include "core/WatchlistManager.h"
#include "ui/Format.h"
#include "ui/Theme.h"

using namespace ftxui;

WatchlistPanel::WatchlistPanel(const WatchlistManager& watchlists, const MarketDataService& market)
    : watchlists_(watchlists), market_(market) {}

// Returns a copy: a snapshot, so the caller is safe even if the list changes afterwards.
std::vector<std::string> WatchlistPanel::visibleSymbols() const {
    // The list may have been removed (for example by undo), so check before symbols() throws.
    if (!currentList_.empty() && watchlists_.hasList(currentList_)) {
        return watchlists_.symbols(currentList_);
    }
    std::vector<std::string> all;
    for (const Quote& q : market_.search("")) {
        all.push_back(q.symbol);
    }
    return all;
}

std::string WatchlistPanel::selectedSymbol() const {
    std::vector<std::string> symbols = visibleSymbols();
    return cursor_ < symbols.size() ? symbols[cursor_] : "";
}

void WatchlistPanel::showList(const std::string& name) {
    currentList_ = name;
    cursor_ = 0;
}

void WatchlistPanel::switchList(int step) {
    std::vector<std::string> views = watchlists_.listNames();
    views.insert(views.begin(), "");  // "" is the all-symbols view
    int current = 0;
    for (std::size_t i = 0; i < views.size(); ++i) {
        if (views[i] == currentList_) {
            current = static_cast<int>(i);
        }
    }
    int count = static_cast<int>(views.size());
    int next = ((current + step) % count + count) % count;  // wraps both ways
    showList(views[static_cast<std::size_t>(next)]);
}

std::string WatchlistPanel::title() const {
    if (!currentList_.empty() && watchlists_.hasList(currentList_)) {
        return "Watchlist " + currentList_;
    }
    return "All symbols";
}

Element WatchlistPanel::render(bool focused) {
    std::vector<std::string> symbols = visibleSymbols();
    if (symbols.empty()) {
        return text("No symbols") | color(theme::muted);
    }
    if (cursor_ >= symbols.size()) {
        cursor_ = symbols.size() - 1;  // the list got shorter since the last frame
    }

    Elements rows;
    for (std::size_t i = 0; i < symbols.size(); ++i) {
        // Raw pointer: non-owning view into the market's quotes; nullptr if the symbol is unknown.
        const Quote* q = market_.find(symbols[i]);
        Element change = text("");
        Element last = text("no quote") | color(theme::muted);
        if (q != nullptr) {
            last = text(format::price(q->last));
            change = text(format::percent(q->changePct())) |
                     color(q->changePct() < 0 ? theme::down : theme::up);
        }
        Element row = hbox({
            text(symbols[i]) | size(WIDTH, EQUAL, 7),
            filler(),
            last,
            change | align_right | size(WIDTH, EQUAL, 9),
        });
        if (i == cursor_) {
            // focus tells frame which row to keep on screen when the list is longer than the panel.
            row = focused ? (row | inverted | focus) : (row | bold | focus);
        }
        rows.push_back(row);
    }
    return vbox(std::move(rows)) | vscroll_indicator | frame;
}

bool WatchlistPanel::handleEvent(const Event& event) {
    if (event == Event::ArrowRight || event == Event::Character('l')) {
        switchList(1);
        return true;
    }
    if (event == Event::ArrowLeft || event == Event::Character('h')) {
        switchList(-1);
        return true;
    }
    std::size_t count = visibleSymbols().size();
    if (count == 0) {
        return false;
    }
    if (cursor_ >= count) {
        cursor_ = count - 1;  // the list may have shrunk since the last frame
    }
    if (event == Event::ArrowDown || event == Event::Character('j')) {
        if (cursor_ + 1 < count) {
            ++cursor_;
        }
        return true;
    }
    if (event == Event::ArrowUp || event == Event::Character('k')) {
        if (cursor_ > 0) {
            --cursor_;
        }
        return true;
    }
    return false;
}
