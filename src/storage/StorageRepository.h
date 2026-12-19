// Owner: Raby Meelar
// Design pattern: Repository.
// The only place that knows how watchlists and the portfolio are stored on disk.
// The domain classes never touch files themselves.
//
// File formats (all CSV, created on first save):
//   user/watchlists.csv    list,symbol             one row per symbol; "list," keeps an empty list
//   user/portfolio.csv     starting_cash,cash      one row; cash is a check on the replayed trades
//   user/transactions.csv  side,symbol,quantity,price   side is buy or sell, oldest first
// Positions are not stored: PortfolioManager rebuilds them by replaying the trades.
#pragma once

#include <string>

class WatchlistManager;
class PortfolioManager;

class StorageRepository {
public:
    explicit StorageRepository(std::string userDir);

    // Save functions create the user folder if needed. They throw runtime_error if a file cannot be written.
    void saveWatchlists(const WatchlistManager& watchlists) const;
    void savePortfolio(const PortfolioManager& portfolio) const;

    // A missing or empty file means "first run" and leaves the object as it is.
    // A malformed file throws runtime_error with the file name and line.
    void loadWatchlists(WatchlistManager& watchlists);
    void loadPortfolio(PortfolioManager& portfolio);

private:
    void ensureFolder() const;
    std::string pathOf(const std::string& fileName) const;

    std::string userDir_;
};
