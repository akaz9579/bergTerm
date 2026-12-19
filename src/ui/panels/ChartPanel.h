// Owner: Aman Kazi
// Shows the price history of the selected symbol as an ASCII chart.
// Seams: reads MarketDataService (Adib) and displays AsciiChart output (Adib).
#pragma once

#include <cstddef>
#include <map>
#include <string>

#include "ui/IPanel.h"

class MarketDataService;

class ChartPanel : public IPanel {
public:
    explicit ChartPanel(MarketDataService& market);

    void setSymbol(const std::string& symbol);
    // The space available inside the panel border, in characters. Workspace sets it every frame.
    void setArea(int width, int height);
    // Forgets remembered history errors, so the next frame tries again (after a refresh).
    void clearFailures();

    std::string title() const override;
    ftxui::Element render(bool focused) override;
    bool handleEvent(const ftxui::Event& event) override;

private:
    // Non-const reference: history() caches on first use. The service outlives the panel.
    MarketDataService& market_;
    std::string symbol_;
    int width_ = 0;
    int height_ = 0;
    std::size_t daysShown_ = 0;  // for the title, set by render()
    // Symbol -> error message for history files that failed to load, so a bad
    // file is read once, not on every frame.
    std::map<std::string, std::string> failures_;
};
