// Owner: Aman Kazi
// Shows the quote for the selected symbol. Seam: reads MarketDataService (Adib).
#pragma once

#include <string>

#include "ui/IPanel.h"

class MarketDataService;

class QuotePanel : public IPanel {
public:
    explicit QuotePanel(const MarketDataService& market);

    void setSymbol(const std::string& symbol);

    std::string title() const override;
    ftxui::Element render(bool focused) override;
    bool handleEvent(const ftxui::Event& event) override;

private:
    // Const reference: the panel only reads quotes, and the service outlives the panel.
    const MarketDataService& market_;
    std::string symbol_;
};
