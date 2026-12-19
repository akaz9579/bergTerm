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
    if (showingSearch_) {
        std::vector<std::string> found;
        for (const SearchResult& r : searchResults_) {
            found.push_back(r.symbol);
        }
        return found;
    }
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
    showingSearch_ = false;
    currentList_ = name;
    cursor_ = 0;
}

// By value then moved: the panel keeps its own copies with no extra copying.
void WatchlistPanel::showSearchResults(std::string query, std::vector<SearchResult> results) {
    showingSearch_ = true;
    searchQuery_ = std::move(query);
    searchResults_ = std::move(results);
    cursor_ = 0;
}

void WatchlistPanel::switchList(int step) {
    if (showingSearch_) {
        showList(currentList_);  // leave the results and go back to the list shown before
        return;
    }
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
    if (showingSearch_) {
        return "Search " + searchQuery_ + ", Enter opens";
    }
    if (!currentList_.empty() && watchlists_.hasList(currentList_)) {
        return "Watchlist " + currentList_;
    }
    return "All symbols";
}

Element WatchlistPanel::render(bool focused) {
    std::vector<std::string> symbols = visibleSymbols();
    if (symbols.empty()) {
        return text(showingSearch_ ? "No matches. h or l goes back." : "No symbols") | color(theme::muted);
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
        if (showingSearch_ && q == nullptr) {
            // Not loaded yet: show the name instead of a price.
            const SearchResult& r = searchResults_[i];
            row = hbox({
                text(symbols[i]) | size(WIDTH, EQUAL, 9),
                text(r.name) | color(theme::muted) | flex,
                text(" " + r.exchange) | color(theme::muted),
            });
        }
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
