// Owner: Aman Kazi
// DES: Company description. Name, sector, industry, market cap, P/E, 52-week range, employees, website and the business summary.
// Phase 6. Until it is built, this placeholder says so.
#pragma once

#include <string>

#include "ui/FunctionPanel.h"

class ResearchService;
class MarketDataService;

class DescriptionPanel : public FunctionPanel {
public:
    // References: TerminalApp owns both services, and they outlive the workspace and its panels.
    DescriptionPanel(ResearchService& research, MarketDataService& market);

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
