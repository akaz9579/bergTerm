// Owner: Raby Meelar
// One simulated trade. Stored in history, saved to user/transactions.csv,
// and passed to PortfolioManager::revert() when a command is undone.
#pragma once

#include <string>

enum class Side { Buy, Sell };

struct Transaction {
    Side side = Side::Buy;
    std::string symbol;
    int quantity = 0;
    double price = 0.0;  // price per share at the time of the trade
};
