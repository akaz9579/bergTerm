// Owner: Raby Meelar
// The simulated portfolio: cash, positions and the trade history.
// It is the subject in the Observer pattern: it notifies observers after every change.
//
// Cash and positions are always the result of replaying the trade history on
// top of the starting cash. That makes revert() exact (it removes one trade and
// replays the rest) and lets a saved portfolio be rebuilt from its trades.
#pragma once

#include <string>
#include <vector>

#include "core/IObserver.h"
#include "core/Position.h"
#include "core/Transaction.h"

class MarketDataService;  // forward declaration: only used by reference below

class PortfolioManager {
public:
    explicit PortfolioManager(double startingCash);

    // A copy would carry the observer pointers and notify panels that never
    // registered with it, so copying is disabled.
    PortfolioManager(const PortfolioManager&) = delete;
    PortfolioManager& operator=(const PortfolioManager&) = delete;

    double startingCash() const;
    double cash() const;
    const std::vector<Position>& positions() const;
    const std::vector<Transaction>& transactions() const;

    // Both throw std::invalid_argument for a quantity or price that is not positive.
    void buy(const std::string& symbol, int qty, double price);   // throws runtime_error on insufficient cash
    void sell(const std::string& symbol, int qty, double price);  // throws runtime_error on insufficient shares

    // Removes the most recent trade equal to t and replays the rest (used by command undo).
    // Throws invalid_argument if t is not in the history, runtime_error if a later trade
    // would no longer be possible. On any throw, nothing changes.
    void revert(const Transaction& t);

    // Replaces the whole state with what StorageRepository loaded from disk.
    // Throws runtime_error if the trades cannot be replayed; on a throw, nothing changes.
    // Trades by value: the portfolio takes ownership of the list (callers can move it in).
    void restore(double startingCash, std::vector<Transaction> transactions);

    // Cash plus every position valued at its last quote (or its average cost if it has no quote).
    double totalValue(const MarketDataService& market) const;

    void addObserver(IObserver* o);
    void removeObserver(IObserver* o);

private:
    // Applies one trade to the given cash and positions. Reference parameters,
    // because buy, sell and replay all work on scratch copies and commit only on success.
    static void applyTrade(const Transaction& t, double& cash, std::vector<Position>& positions);
    // Replays every trade from startingCash into cash and positions.
    static void replay(double startingCash, const std::vector<Transaction>& transactions,
                       double& cash, std::vector<Position>& positions);
    // Shared by buy and sell: validate, apply to copies, then commit and notify.
    void trade(Side side, const std::string& symbol, int qty, double price);
    void notifyObservers();

    double startingCash_;
    double cash_;
    std::vector<Position> positions_;
    std::vector<Transaction> transactions_;
    // Raw pointers: non-owning. Observers live elsewhere and remove themselves in their destructors.
    std::vector<IObserver*> observers_;
};
