// Owner: Raby Meelar
// FA: Financial analysis. Revenue, net income and diluted EPS for the last four
// fiscal years, newest first, plus the latest year's revenue growth and margin.
#pragma once

#include <string>
#include <vector>

#include "core/Research.h"
#include "ui/FunctionPanel.h"

class ResearchService;
class MarketDataService;

class FinancialsPanel : public FunctionPanel {
public:
    // References: TerminalApp owns both services, and they outlive the workspace and its panels.
    FinancialsPanel(ResearchService& research, MarketDataService& market);

    std::string code() const override;
    void load(const std::string& symbol) override;
    std::string title() const override;
    ftxui::Element render(bool focused) override;
    bool handleEvent(const ftxui::Event& event) override;

private:
    ResearchService& research_;
    MarketDataService& market_;
    std::string symbol_;
    std::string name_;  // company name if the market has a quote for it, else empty
    // By value: a snapshot taken in load(), so render() never fetches and a later
    // ResearchService::clear() cannot leave this screen pointing at freed data.
    std::vector<FinancialYear> years_;
};
