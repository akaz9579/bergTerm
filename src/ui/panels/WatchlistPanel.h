// Owner: Aman Kazi
// Lists symbols with their price and change; arrows or j/k move the cursor.
// Shows the current watchlist, or every sample symbol when no watchlist exists yet.
// Seams: reads WatchlistManager (Raby) and MarketDataService (Adib).
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "ui/IPanel.h"

class WatchlistManager;
class MarketDataService;

class WatchlistPanel : public IPanel {
public:
    WatchlistPanel(const WatchlistManager& watchlists, const MarketDataService& market);

    // The symbol under the cursor, or "" when the list is empty.
    std::string selectedSymbol() const;
    // Shows the named watchlist ("" shows all symbols) with the cursor on its first row.
    void showList(const std::string& name);

    std::string title() const override;
    ftxui::Element render(bool focused) override;
    bool handleEvent(const ftxui::Event& event) override;

private:
    // The symbols currently shown: the watchlist's, or all quotes if there is no watchlist.
    std::vector<std::string> visibleSymbols() const;
    // Left/Right: steps through "all symbols" followed by each watchlist, wrapping around.
    void switchList(int step);

    // Const references: changes go through palette commands, not the panel. Both services outlive the panel.
    const WatchlistManager& watchlists_;
    const MarketDataService& market_;
    // The list is remembered by name, not by pointer, so a removed list cannot leave a dangling pointer.
    std::string currentList_;
    std::size_t cursor_ = 0;
};
