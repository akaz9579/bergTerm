// Owner: Aman Kazi
// CN: Company news. Recent headlines with date and publisher, newest first;
// j and k move through them, and the selected story's link shows underneath.
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "core/Research.h"
#include "ui/FunctionPanel.h"

class ResearchService;
class MarketDataService;

class NewsPanel : public FunctionPanel {
public:
    // References: TerminalApp owns both services, and they outlive the workspace and its panels.
    NewsPanel(ResearchService& research, MarketDataService& market);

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
    std::vector<NewsItem> items_;
    std::size_t cursor_ = 0;
};
