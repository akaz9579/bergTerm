// Owner: Raby Meelar
// ANR: Analyst recommendations. Strong buy to strong sell counts and the mean, high and low price targets.
// Phase 7. Until it is built, this placeholder says so.
#pragma once

#include <string>

#include "ui/FunctionPanel.h"

class ResearchService;
class MarketDataService;

class AnalystPanel : public FunctionPanel {
public:
    // References: TerminalApp owns both services, and they outlive the workspace and its panels.
    AnalystPanel(ResearchService& research, MarketDataService& market);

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
