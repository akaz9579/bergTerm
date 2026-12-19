// Owner: Raby Meelar
// MKT: Market overview. The major US indices and today's most active stocks.
// Market-wide, so it has no symbol. j and k move through the list when it is
// longer than the panel.
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "core/Quote.h"
#include "ui/FunctionPanel.h"

class ResearchService;
class MarketDataService;

class MarketPanel : public FunctionPanel {
public:
    // Reference: TerminalApp owns the research service, and it outlives the workspace and its panels.
    // The market service is not used (MKT has no symbol), but every screen is built the same way.
    MarketPanel(ResearchService& research, MarketDataService& market);

    std::string code() const override;
    void load(const std::string& symbol) override;
    std::string title() const override;
    ftxui::Element render(bool focused) override;
    bool handleEvent(const ftxui::Event& event) override;

private:
    ResearchService& research_;
    // By value: snapshots taken in load(), so render() never fetches and a later
    // ResearchService::clear() cannot leave this screen pointing at freed data.
    std::vector<Quote> indices_;
    std::vector<Quote> active_;
    std::string activeError_;  // why the most active list is missing, if it is
    std::size_t cursor_ = 0;   // row index across both lists, indices first
};
