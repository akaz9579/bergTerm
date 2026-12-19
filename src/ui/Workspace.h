// Owner: Aman Kazi
// Owns the four panels, lays them out, tracks which one has focus, and holds
// the selected symbol that the quote and chart panels show.
// Layout: watchlist above portfolio on the left; quote above chart on the right.
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

#include "ui/IPanel.h"
#include "ui/panels/ChartPanel.h"
#include "ui/panels/PortfolioPanel.h"
#include "ui/panels/QuotePanel.h"
#include "ui/panels/WatchlistPanel.h"

class MarketDataService;
class WatchlistManager;
class PortfolioManager;

class Workspace {
public:
    // References: the services are owned by TerminalApp and passed on to the panels; the services outlive the workspace.
    Workspace(MarketDataService& market, const WatchlistManager& watchlists,
              PortfolioManager& portfolio);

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

private:
    // Draws one panel inside a titled border; the focused panel's border uses the accent colour.
    ftxui::Element framed(IPanel& panel);

    std::string selectedSymbol_;
    // Panels by value: the workspace is their only owner and they never move.
    WatchlistPanel watchlist_;
    PortfolioPanel portfolio_;
    QuotePanel quote_;
    ChartPanel chart_;
    // Raw pointers: non-owning, the Tab order over the four members above.
    std::vector<IPanel*> focusOrder_;
    std::size_t focused_ = 0;
};
