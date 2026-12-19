// Owner: Raby Meelar
#include "core/PortfolioManager.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <limits>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

#include "core/MarketDataService.h"

namespace {

std::string money(double value) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2) << value;
    return out.str();
}

bool sameTrade(const Transaction& a, const Transaction& b) {
    return a.side == b.side && a.symbol == b.symbol && a.quantity == b.quantity && a.price == b.price;
}

// Tiny tolerance so that spending exactly all the cash is not rejected by rounding error.
const double kCashTolerance = 1e-9;

}  // namespace

PortfolioManager::PortfolioManager(double startingCash)
    : startingCash_(startingCash), cash_(startingCash) {}

double PortfolioManager::startingCash() const {
    return startingCash_;
}

double PortfolioManager::cash() const {
    return cash_;
}

const std::vector<Position>& PortfolioManager::positions() const {
    return positions_;
}

const std::vector<Transaction>& PortfolioManager::transactions() const {
    return transactions_;
}

void PortfolioManager::applyTrade(const Transaction& t, double& cash, std::vector<Position>& positions) {
    // trade() checks these too, but replayed trades come from a file that may be hand-edited.
    if (t.quantity <= 0 || t.price <= 0.0) {
        throw std::runtime_error("invalid trade for " + t.symbol + ": quantity and price must be positive");
    }
    // Lambda as a predicate: finds the position for this trade's symbol.
    auto it = std::find_if(positions.begin(), positions.end(),
                           [&t](const Position& p) { return p.symbol == t.symbol; });
    const double amount = t.quantity * t.price;

    if (t.side == Side::Buy) {
        if (amount > cash + kCashTolerance) {
            throw std::runtime_error("not enough cash: need " + money(amount) + ", have " + money(cash));
        }
        if (it == positions.end()) {
            positions.push_back(Position{t.symbol, t.quantity, t.price});
        } else {
            if (it->quantity > std::numeric_limits<int>::max() - t.quantity) {
                throw std::runtime_error("too many shares of " + t.symbol);
            }
            // New average cost: total paid for all shares divided by the share count.
            double totalCost = it->avgCost * it->quantity + amount;
            it->quantity += t.quantity;
            it->avgCost = totalCost / it->quantity;
        }
        cash -= amount;
        if (cash < 0.0) {
            cash = 0.0;  // only rounding error can get here, because of the check above
        }
    } else {
        int held = it == positions.end() ? 0 : it->quantity;
        if (held < t.quantity) {
            throw std::runtime_error("not enough shares of " + t.symbol + ": have " + std::to_string(held));
        }
        it->quantity -= t.quantity;  // selling never changes the average cost
        if (it->quantity == 0) {
            positions.erase(it);
        }
        cash += amount;
    }
}

void PortfolioManager::replay(double startingCash, const std::vector<Transaction>& transactions,
                              double& cash, std::vector<Position>& positions) {
    cash = startingCash;
    positions.clear();
    for (const Transaction& t : transactions) {
        applyTrade(t, cash, positions);
    }
}

void PortfolioManager::trade(Side side, const std::string& symbol, int qty, double price) {
    if (qty <= 0) {
        throw std::invalid_argument("quantity must be a positive whole number");
    }
    if (price <= 0.0) {
        throw std::invalid_argument("price must be positive");
    }
    Transaction t{side, symbol, qty, price};

    // Work on copies so a rejected trade leaves the portfolio untouched.
    double newCash = cash_;
    std::vector<Position> newPositions = positions_;
    applyTrade(t, newCash, newPositions);
    // Reserve first: if growing the vector fails, it fails here, before anything has changed.
    transactions_.reserve(transactions_.size() + 1);

    // Commit: none of these can throw.
    cash_ = newCash;
    positions_ = std::move(newPositions);
    transactions_.push_back(t);
    notifyObservers();
}

void PortfolioManager::buy(const std::string& symbol, int qty, double price) {
    trade(Side::Buy, symbol, qty, price);
}

void PortfolioManager::sell(const std::string& symbol, int qty, double price) {
    trade(Side::Sell, symbol, qty, price);
}

void PortfolioManager::revert(const Transaction& t) {
    // Search from the back: undo removes the most recent matching trade.
    auto match = std::find_if(transactions_.rbegin(), transactions_.rend(),
                              [&t](const Transaction& other) { return sameTrade(t, other); });
    if (match == transactions_.rend()) {
        throw std::invalid_argument("that trade is not in the history");
    }

    // Copy: edit the history off to the side and swap it in only if the replay succeeds.
    std::vector<Transaction> remaining = transactions_;
    // Convert the reverse iterator to an index into the copy.
    std::size_t index = static_cast<std::size_t>(std::distance(match, transactions_.rend())) - 1;
    remaining.erase(remaining.begin() + static_cast<std::ptrdiff_t>(index));

    double newCash = 0.0;
    std::vector<Position> newPositions;
    replay(startingCash_, remaining, newCash, newPositions);  // throws if a later trade breaks

    cash_ = newCash;
    // Move the scratch state in; this commit cannot throw.
    positions_ = std::move(newPositions);
    transactions_ = std::move(remaining);
    notifyObservers();
}

void PortfolioManager::restore(double startingCash, std::vector<Transaction> transactions) {
    double newCash = 0.0;
    std::vector<Position> newPositions;
    replay(startingCash, transactions, newCash, newPositions);

    startingCash_ = startingCash;
    cash_ = newCash;
    // Move the scratch state in; this commit cannot throw.
    positions_ = std::move(newPositions);
    transactions_ = std::move(transactions);
    notifyObservers();
}

double PortfolioManager::totalValue(const MarketDataService& market) const {
    double total = cash_;
    for (const Position& p : positions_) {
        // Raw pointer: non-owning view into the market's quotes; nullptr if the symbol is unknown.
        const Quote* q = market.find(p.symbol);
        total += p.quantity * (q != nullptr ? q->last : p.avgCost);
    }
    return total;
}

void PortfolioManager::addObserver(IObserver* o) {
    // Ignore nullptr and duplicates, so each observer hears about a change exactly once.
    if (o != nullptr && std::find(observers_.begin(), observers_.end(), o) == observers_.end()) {
        observers_.push_back(o);
    }
}

void PortfolioManager::removeObserver(IObserver* o) {
    // erase-remove idiom: remove() shifts the others forward, erase() drops the leftover tail.
    observers_.erase(std::remove(observers_.begin(), observers_.end(), o), observers_.end());
}

void PortfolioManager::notifyObservers() {
    // Loop over a copy: an observer may remove itself while being notified,
    // which would invalidate iterators into observers_ itself.
    std::vector<IObserver*> toNotify = observers_;
    for (IObserver* o : toNotify) {
        o->onPortfolioChanged();
    }
}
