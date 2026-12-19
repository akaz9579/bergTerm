// Owner: Aman Kazi
// HP: Historical prices. A table of daily open, high, low, close and volume, newest first; j and k scroll.
// Phase 6. Until it is built, this placeholder says so.
#pragma once

#include <string>

#include "ui/FunctionPanel.h"

class ResearchService;
class MarketDataService;

class HistoryPanel : public FunctionPanel {
public:
    // References: TerminalApp owns both services, and they outlive the workspace and its panels.
    HistoryPanel(ResearchService& research, MarketDataService& market);

    std::string code() const override;
    void load(const std::string& symbol) override;
    std::string title() const override;
    ftxui::Element render(bool focused) override;
    bool handleEvent(const ftxui::Event& event) override;

private:
    ResearchService& research_;
    MarketDataService& market_;
    std::string symbol_;
};
