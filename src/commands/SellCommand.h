// Owner: Aman Kazi
// Command pattern: sells shares at the current quote. Undo reverts that exact trade.
// Seam: calls PortfolioManager (Raby) and MarketDataService (Adib).
#pragma once

#include <string>

#include "commands/ICommand.h"
#include "core/Transaction.h"

class PortfolioManager;
class MarketDataService;

class SellCommand : public ICommand {
public:
    SellCommand(PortfolioManager& portfolio, const MarketDataService& market,
                std::string symbol, int quantity);

    void execute() override;
    void undo() override;
    std::string name() const override;

private:
    // References: both services are owned by TerminalApp and outlive every command.
    PortfolioManager& portfolio_;
    const MarketDataService& market_;
    std::string symbol_;
    int quantity_;
    // Copy of the trade that execute() made, so undo() reverts exactly that one.
    Transaction done_;
};
