// Owner: Aman Kazi
#include "ui/Workspace.h"

#include <utility>

#include <ftxui/screen/terminal.hpp>

#include "ui/Theme.h"

using namespace ftxui;

namespace {
const int kLeftColumnWidth = 40;
const int kPortfolioHeight = 12;
const int kQuoteHeight = 7;
// Must match TerminalApp::run(), which draws a status line and a palette line below the workspace.
const int kBottomBarRows = 2;
const int kBorder = 2;         // one border line or column on each side of a panel
const int kPadding = 2;        // one space of padding on each side, added in framed()
}  // namespace

Workspace::Workspace(MarketDataService& market, const WatchlistManager& watchlists,
                     PortfolioManager& portfolio)
    : watchlist_(watchlists, market),
      portfolio_(portfolio, market),
      quote_(market),
      chart_(market),
      focusOrder_{&watchlist_, &portfolio_, &quote_, &chart_} {}

Element Workspace::framed(IPanel& panel) {
    const bool focused = focusOrder_[focused_] == &panel;
    // Content first: a panel may update its title while rendering (the chart's day count).
    // The outer colour paints the border; the content resets to the default text colour.
    // One column of padding on each side keeps text off the border.
    Element content = hbox({text(" "), panel.render(focused) | flex, text(" ")}) | color(Color::Default);
    Element title = text(" " + panel.title() + " ") | color(focused ? theme::accent : theme::muted);
    return window(title, content) | color(focused ? theme::accent : theme::border);
}

Element Workspace::render() {
    // The chart needs to know its size before drawing. Work it out from the
    // terminal size and the fixed sizes of everything around it.
    const ftxui::Dimensions terminal = ftxui::Terminal::Size();
    chart_.setArea(terminal.dimx - kLeftColumnWidth - kBorder - kPadding,
                   terminal.dimy - kBottomBarRows - kQuoteHeight - kBorder);

    Element left = vbox({
                       framed(watchlist_) | flex,
                       framed(portfolio_) | size(HEIGHT, EQUAL, kPortfolioHeight),
                   }) |
                   size(WIDTH, EQUAL, kLeftColumnWidth);
    Element right = vbox({
                        framed(quote_) | size(HEIGHT, EQUAL, kQuoteHeight),
                        framed(chart_) | flex,
                    }) |
                    flex;
    return hbox({left, right});
}

bool Workspace::handleEvent(const Event& event) {
    // Raw pointer: non-owning view of the focused panel, which Workspace owns.
    IPanel* panel = focusOrder_[focused_];
    bool used = panel->handleEvent(event);
    if (used && panel == &watchlist_) {
        selectFromWatchlist();  // moving the watchlist cursor changes the selected symbol
    }
    return used;
}

void Workspace::focusNext() {
    focused_ = (focused_ + 1) % focusOrder_.size();
}

const std::string& Workspace::selectedSymbol() const {
    return selectedSymbol_;
}

void Workspace::selectSymbol(const std::string& symbol) {
    selectedSymbol_ = symbol;
    quote_.setSymbol(symbol);
    chart_.setSymbol(symbol);
}

void Workspace::showWatchlist(const std::string& name) {
    watchlist_.showList(name);
}

void Workspace::selectFromWatchlist() {
    std::string symbol = watchlist_.selectedSymbol();
    if (!symbol.empty()) {
        selectSymbol(symbol);
    }
}

// By value then moved on: the panel ends up with the only copy.
void Workspace::showSearchResults(std::string query, std::vector<SearchResult> results) {
    watchlist_.showSearchResults(std::move(query), std::move(results));
}

bool Workspace::watchlistHasFocus() const {
    return focusOrder_[focused_] == &watchlist_;
}

std::string Workspace::watchlistSymbol() const {
    return watchlist_.selectedSymbol();
}

void Workspace::marketChanged() {
    portfolio_.refresh();
    chart_.clearFailures();  // a refresh may have fixed a history that failed before
}
