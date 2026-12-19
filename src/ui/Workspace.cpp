// Owner: Aman Kazi
#include "ui/Workspace.h"

#include <cctype>
#include <stdexcept>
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

Workspace::Workspace(MarketDataService& market, ResearchService& research,
                     const WatchlistManager& watchlists, PortfolioManager& portfolio)
    : watchlist_(watchlists, market),
      portfolio_(portfolio, market),
      quote_(market),
      chart_(market),
      description_(research, market),
      history_(research, market),
      news_(research, market),
      financials_(research, market),
      analysts_(research, market),
      market_(research, market),
      functions_{&description_, &history_, &news_, &financials_, &analysts_, &market_},
      quoteLayout_{&watchlist_, &portfolio_, &quote_, &chart_} {}

std::vector<IPanel*> Workspace::visiblePanels() const {
    if (active_ != nullptr) {
        return {quoteLayout_[0], quoteLayout_[1], active_};  // the screen replaces quote and chart
    }
    return quoteLayout_;
}

IPanel* Workspace::focusedPanel() const {
    std::vector<IPanel*> panels = visiblePanels();
    return panels[focused_ < panels.size() ? focused_ : 0];
}

Element Workspace::framed(IPanel& panel) {
    const bool focused = focusedPanel() == &panel;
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
    Element right = active_ != nullptr ? framed(*active_) | flex
                                       : vbox({
                                             framed(quote_) | size(HEIGHT, EQUAL, kQuoteHeight),
                                             framed(chart_) | flex,
                                         }) | flex;
    return hbox({left, right});
}

bool Workspace::handleEvent(const Event& event) {
    // Raw pointer: non-owning view of the focused panel, which Workspace owns.
    IPanel* panel = focusedPanel();
    bool used = panel->handleEvent(event);
    if (used && panel == &watchlist_) {
        selectFromWatchlist();  // moving the watchlist cursor changes the selected symbol
    }
    return used;
}

void Workspace::focusNext() {
    focused_ = (focused_ + 1) % visiblePanels().size();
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
    return focusedPanel() == &watchlist_;
}

std::string Workspace::watchlistSymbol() const {
    return watchlist_.selectedSymbol();
}

void Workspace::marketChanged() {
    portfolio_.refresh();
    chart_.clearFailures();  // a refresh may have fixed a history that failed before
}

bool Workspace::isFunctionCode(const std::string& code) const {
    std::string upper;
    for (char c : code) {
        upper += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    for (const FunctionPanel* f : functions_) {
        if (f->code() == upper) {
            return true;
        }
    }
    return false;
}

void Workspace::showFunction(const std::string& code, const std::string& symbol) {
    // Raw pointer: non-owning, one of this object's members.
    FunctionPanel* screen = nullptr;
    for (FunctionPanel* f : functions_) {
        if (f->code() == code) {
            screen = f;
        }
    }
    if (screen == nullptr) {
        throw std::invalid_argument("no function screen called " + code);
    }
    screen->load(symbol);  // may throw; nothing below runs, so the view is unchanged
    if (!symbol.empty()) {
        selectSymbol(symbol);
    }
    active_ = screen;
    functionSymbol_ = symbol;
    focused_ = 2;  // the screen itself, so j and k scroll it straight away
}

void Workspace::closeFunction() {
    active_ = nullptr;
    functionSymbol_.clear();
    focused_ = 0;
}

bool Workspace::functionOpen() const {
    return active_ != nullptr;
}

void Workspace::reloadFunction() {
    if (active_ != nullptr) {
        active_->load(functionSymbol_);
    }
}

Workspace::View Workspace::currentView() const {
    return View{selectedSymbol_, active_ != nullptr ? active_->code() : "", functionSymbol_};
}

void Workspace::restoreView(const View& view) {
    if (view.function.empty()) {
        closeFunction();
    } else {
        try {
            showFunction(view.function, view.functionSymbol);
        } catch (...) {
            selectSymbol(view.symbol);  // keep the selection right even if the screen cannot reload
            throw;
        }
    }
    selectSymbol(view.symbol);
}
