// Owner: Raby Meelar
#include "storage/StorageRepository.h"

#include <cmath>
#include <filesystem>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

#include "core/PortfolioManager.h"
#include "core/WatchlistManager.h"
#include "storage/Csv.h"

namespace {

const csv::Row kWatchlistHeader = {"list", "symbol"};
const csv::Row kPortfolioHeader = {"starting_cash", "cash"};
const csv::Row kTransactionHeader = {"side", "symbol", "quantity", "price"};

// True if the file exists and is not empty. A 0-byte file (for example after a
// crash before the first save finished) is treated the same as a missing one.
bool hasData(const std::string& path) {
    std::error_code error;
    return std::filesystem::exists(path, error) && std::filesystem::file_size(path, error) > 0 && !error;
}

std::string twoDecimals(double value) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2) << value;
    return out.str();
}

}  // namespace

// By value then moved: the object keeps its own copy of the string, with no extra copy.
StorageRepository::StorageRepository(std::string userDir) : userDir_(std::move(userDir)) {}

void StorageRepository::ensureFolder() const {
    std::filesystem::create_directories(userDir_);
}

std::string StorageRepository::pathOf(const std::string& fileName) const {
    return userDir_ + "/" + fileName;
}

void StorageRepository::saveWatchlists(const WatchlistManager& watchlists) const {
    ensureFolder();
    std::vector<csv::Row> rows;
    for (const std::string& list : watchlists.listNames()) {
        const std::vector<std::string>& symbols = watchlists.symbols(list);
        if (symbols.empty()) {
            rows.push_back({list, ""});  // keeps an empty list across restarts
        }
        for (const std::string& symbol : symbols) {
            rows.push_back({list, symbol});
        }
    }
    csv::writeFile(pathOf("watchlists.csv"), kWatchlistHeader, rows);
}

void StorageRepository::loadWatchlists(WatchlistManager& watchlists) {
    const std::string path = pathOf("watchlists.csv");
    if (!hasData(path)) {
        return;  // first run
    }
    int line = 1;
    for (const csv::Row& row : csv::readFile(path, kWatchlistHeader)) {
        ++line;
        const std::string& list = row[0];
        const std::string& symbol = row[1];
        // WatchlistManager throws invalid_argument for bad names or duplicates;
        // report those as a file problem with the line number.
        try {
            if (!watchlists.hasList(list)) {
                watchlists.createList(list);
            }
            if (!symbol.empty()) {
                watchlists.addSymbol(list, symbol);
            }
        } catch (const std::exception& e) {
            throw std::runtime_error(path + ":" + std::to_string(line) + ": " + e.what());
        }
    }
}

void StorageRepository::savePortfolio(const PortfolioManager& portfolio) const {
    ensureFolder();
    csv::writeFile(pathOf("portfolio.csv"), kPortfolioHeader,
                   {{twoDecimals(portfolio.startingCash()), twoDecimals(portfolio.cash())}});

    std::vector<csv::Row> rows;
    for (const Transaction& t : portfolio.transactions()) {
        // 15 significant digits reproduce any price that came from a decimal CSV
        // field (like 198.74) exactly, so it reads back as the same double.
        std::ostringstream price;
        price << std::setprecision(15) << t.price;
        rows.push_back({t.side == Side::Buy ? "buy" : "sell", t.symbol, std::to_string(t.quantity),
                        price.str()});
    }
    csv::writeFile(pathOf("transactions.csv"), kTransactionHeader, rows);
}

void StorageRepository::loadPortfolio(PortfolioManager& portfolio) {
    const std::string summaryPath = pathOf("portfolio.csv");
    const std::string tradesPath = pathOf("transactions.csv");
    if (!hasData(summaryPath)) {
        // Trades without a summary means portfolio.csv was lost; refuse, so saving
        // stays off and the trades are not overwritten by an empty portfolio.
        if (hasData(tradesPath)) {
            throw std::runtime_error(summaryPath + ": missing or empty, but transactions.csv has trades");
        }
        return;  // first run
    }

    std::vector<csv::Row> summary = csv::readFile(summaryPath, kPortfolioHeader);
    if (summary.size() != 1) {
        throw std::runtime_error(summaryPath + ": expected exactly one row");
    }
    const double startingCash = csv::toDouble(summary[0][0], summaryPath, 2);
    const double savedCash = csv::toDouble(summary[0][1], summaryPath, 2);

    std::vector<Transaction> trades;
    if (hasData(tradesPath)) {
        int line = 1;
        for (const csv::Row& row : csv::readFile(tradesPath, kTransactionHeader)) {
            ++line;
            Transaction t;
            if (row[0] == "buy") {
                t.side = Side::Buy;
            } else if (row[0] == "sell") {
                t.side = Side::Sell;
            } else {
                throw std::runtime_error(tradesPath + ":" + std::to_string(line) +
                                         ": side must be buy or sell, found '" + row[0] + "'");
            }
            t.symbol = row[1];
            t.quantity = csv::toInt(row[2], tradesPath, line);
            t.price = csv::toDouble(row[3], tradesPath, line);
            trades.push_back(t);
        }
    }

    // Replay into a scratch portfolio first, so a bad file never touches the real one.
    PortfolioManager check(startingCash);
    try {
        // Copy: the scratch portfolio gets its own trades; the real one gets the original below.
        check.restore(startingCash, trades);
    } catch (const std::runtime_error& e) {
        throw std::runtime_error(tradesPath + ": trades do not replay: " + e.what());
    }
    // The saved cash is rounded to cents, so allow up to one cent of difference.
    if (std::fabs(check.cash() - savedCash) > 0.01) {
        throw std::runtime_error(summaryPath + ": cash " + twoDecimals(savedCash) +
                                 " does not match the trades (" + twoDecimals(check.cash()) + ")");
    }
    // Move: the real portfolio takes ownership of the verified trades.
    portfolio.restore(startingCash, std::move(trades));
}
