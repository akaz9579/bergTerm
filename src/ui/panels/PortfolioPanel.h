// Owner: Aman Kazi
// Shows cash, positions and total value. It is an observer of PortfolioManager,
// so it hears about every trade (Observer pattern).
// Seams: reads PortfolioManager (Raby) and MarketDataService (Adib).
#pragma once

#include <string>
#include <vector>

#include "core/IObserver.h"
#include "core/Position.h"
#include "ui/IPanel.h"

class PortfolioManager;
class MarketDataService;

class PortfolioPanel : public IPanel, public IObserver {
public:
    PortfolioPanel(PortfolioManager& portfolio, const MarketDataService& market);
    ~PortfolioPanel() override;  // removes itself from the portfolio's observer list

    // The portfolio stores a pointer to this object, so a copy would leave a
    // pointer the portfolio does not know about. Copying is disabled.
    PortfolioPanel(const PortfolioPanel&) = delete;
    PortfolioPanel& operator=(const PortfolioPanel&) = delete;

    void onPortfolioChanged() override;

    std::string title() const override;
    ftxui::Element render(bool focused) override;
    bool handleEvent(const ftxui::Event& event) override;

private:
    // Copies the portfolio's numbers into the snapshot below. Called once at start
    // and then only from onPortfolioChanged(), so render() shows the last notified state.
    void refresh();

    // Non-const reference: needed to add and remove this panel as an observer. The portfolio outlives the panel.
    PortfolioManager& portfolio_;
    // Const reference: only reads prices for the total value. The service outlives the panel.
    const MarketDataService& market_;

    // Snapshot of the portfolio, copied by value so render() never reaches into the manager.
    double cash_ = 0.0;
    double total_ = 0.0;
    std::vector<Position> positions_;
};
