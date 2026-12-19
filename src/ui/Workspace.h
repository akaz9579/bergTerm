// Owner: Aman Kazi
// Owns the panels, lays them out, tracks which one has focus, and holds the
// selected symbol that the quote and chart panels show.
// Layout: watchlist above portfolio on the left. On the right, quote above
// chart, or one function screen (DES, HP, ...) filling the whole right side.
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

#include "ui/FunctionPanel.h"
#include "ui/IPanel.h"
#include "ui/functions/AnalystPanel.h"
#include "ui/functions/DescriptionPanel.h"
#include "ui/functions/FinancialsPanel.h"
#include "ui/functions/HistoryPanel.h"
#include "ui/functions/MarketPanel.h"
#include "ui/functions/NewsPanel.h"
#include "ui/panels/ChartPanel.h"
#include "ui/panels/PortfolioPanel.h"
#include "ui/panels/QuotePanel.h"
#include "ui/panels/WatchlistPanel.h"

class MarketDataService;
class ResearchService;
class WatchlistManager;
class PortfolioManager;

class Workspace {
public:
    // References: the services are owned by TerminalApp and passed on to the panels; the services outlive the workspace.
    Workspace(MarketDataService& market, ResearchService& research,
              const WatchlistManager& watchlists, PortfolioManager& portfolio);

    // focusOrder_ points at this object's own members, so a copy would point
    // into the original. Copying is disabled.
    Workspace(const Workspace&) = delete;
    Workspace& operator=(const Workspace&) = delete;

    ftxui::Element render();
    bool handleEvent(const ftxui::Event& event);  // sends keys to the focused panel
    void focusNext();                             // Tab

    const std::string& selectedSymbol() const;
    void selectSymbol(const std::string& symbol);
    // Selects whatever the watchlist cursor is on; called after data loads.
    void selectFromWatchlist();
    // Switches the watchlist panel to the named list.
    void showWatchlist(const std::string& name);
    // Shows search results in the watchlist panel.
    void showSearchResults(std::string query, std::vector<SearchResult> results);
    // True when the watchlist panel has focus (Enter then opens the row under the cursor).
    bool watchlistHasFocus() const;
    // The row under the watchlist cursor, or "".
    std::string watchlistSymbol() const;
    // Prices changed (refresh): the portfolio panel recomputes its total value and
    // the chart retries any history that failed before.
    void marketChanged();

    // ---- Function screens -------------------------------------------------
    // Opens the screen for code ("DES", ...) on symbol ("" for MKT). Loads its data
    // first, so if that throws (std::runtime_error) the screen does not change.
    // A non-empty symbol also becomes the selected symbol.
    // Throws std::invalid_argument for an unknown code.
    void showFunction(const std::string& code, const std::string& symbol);
    // Back to the quote and chart.
    void closeFunction();
    bool functionOpen() const;
    // Loads the open screen's data again (after a refresh). Throws like showFunction.
    void reloadFunction();
    // True if code names a function screen, ignoring case.
    bool isFunctionCode(const std::string& code) const;

    // Everything that decides what is on the right side, so a command can put it back on undo.
    struct View {
        std::string symbol;          // the selected symbol
        std::string function;        // the open screen's code, or "" for quote and chart
        std::string functionSymbol;  // the symbol that screen shows
    };
    View currentView() const;
    // Throws like showFunction if the old screen's data cannot be loaded again.
    void restoreView(const View& view);

private:
    // Draws one panel inside a titled border; the focused panel's border uses the accent colour.
    ftxui::Element framed(IPanel& panel);

    std::string selectedSymbol_;
    // Panels by value: the workspace is their only owner and they never move.
    WatchlistPanel watchlist_;
    PortfolioPanel portfolio_;
    QuotePanel quote_;
    ChartPanel chart_;
    // Function screens by value, one of each, owned like the panels above.
    DescriptionPanel description_;
    HistoryPanel history_;
    NewsPanel news_;
    FinancialsPanel financials_;
    AnalystPanel analysts_;
    MarketPanel market_;
    // Raw pointers: non-owning, every function screen above, for lookup by code.
    std::vector<FunctionPanel*> functions_;
    // Raw pointer: non-owning, the open screen (one of the members above), or nullptr.
    FunctionPanel* active_ = nullptr;
    std::string functionSymbol_;
    // Raw pointers: non-owning, watchlist, portfolio, quote and chart in Tab order.
    std::vector<IPanel*> quoteLayout_;

    // The panels on screen now, in Tab order. Raw pointers: non-owning, all members of this object.
    std::vector<IPanel*> visiblePanels() const;
    // Raw pointer: non-owning, the panel with focus.
    IPanel* focusedPanel() const;
    std::size_t focused_ = 0;  // index into visiblePanels()
};
