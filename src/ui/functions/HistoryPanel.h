// Owner: Aman Kazi
// HP: Historical prices. A table of daily open, high, low, close, change and
// volume for six months, newest first; j and k move through the days.
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "core/Research.h"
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
    // Snapshot by value: render() draws this copy and never fetches.
    std::vector<PriceBar> bars_;
    std::size_t cursor_ = 0;
};
