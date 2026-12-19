// Owner: Raby Meelar
// ANR: Analyst recommendations. Strong buy to strong sell counts as text bars,
// the consensus, and the mean, high and low price targets against the current price.
#pragma once

#include <string>

#include "core/Research.h"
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
    // By value: a snapshot taken in load(), so render() never fetches and a later
    // ResearchService::clear() cannot leave this screen pointing at freed data.
    AnalystSummary summary_;
};
