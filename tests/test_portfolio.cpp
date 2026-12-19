// Owner: Raby Meelar
// Tests for PortfolioManager, WatchlistManager and StorageRepository.
#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "TestRunner.h"
#include "core/IDataSource.h"
#include "core/MarketDataService.h"
#include "core/PortfolioManager.h"
#include "core/WatchlistManager.h"
#include "storage/StorageRepository.h"

using test::check;

namespace {

bool near(double a, double b) {
    return std::fabs(a - b) < 1e-9;
}

// Returns the position for symbol, or nullptr. Raw pointer: non-owning view into the portfolio.
const Position* positionOf(const PortfolioManager& p, const std::string& symbol) {
    for (const Position& pos : p.positions()) {
        if (pos.symbol == symbol) {
            return &pos;
        }
    }
    return nullptr;
}

class OneQuoteSource : public IDataSource {
public:
    std::vector<Quote> loadQuotes() override { return {{"AAA", "Alpha", 12.0, 10.0}}; }
    PriceHistory loadHistory(const std::string& symbol) override { return PriceHistory(symbol, {}); }
    std::vector<Quote> fetchQuotes(const std::vector<std::string>& /*symbols*/) override { return {}; }
    std::vector<SearchResult> search(const std::string& /*query*/) override { return {}; }
    std::string label() const override { return "one quote"; }
};

void testBuyAndSell() {
    PortfolioManager p(1000.0);
    p.buy("AAA", 10, 10.0);
    check(near(p.cash(), 900.0), "buy 10 at 10 costs 100");
    p.buy("AAA", 10, 20.0);
    // Non-owning view into the portfolio; re-fetched after every trade because trades reallocate.
    const Position* pos = positionOf(p, "AAA");
    check(pos != nullptr && pos->quantity == 20 && near(pos->avgCost, 15.0),
          "average cost is weighted: 10 at 10 and 10 at 20 gives 15");

    p.sell("AAA", 5, 30.0);
    pos = positionOf(p, "AAA");
    check(pos != nullptr && pos->quantity == 15 && near(pos->avgCost, 15.0),
          "selling keeps the average cost");
    check(near(p.cash(), 850.0), "sell 5 at 30 adds 150");

    p.sell("AAA", 15, 10.0);
    check(positionOf(p, "AAA") == nullptr, "selling everything removes the position");
    check(p.transactions().size() == 4, "every trade is recorded");
}

void testRejectedTrades() {
    PortfolioManager p(100.0);
    check(test::throws<std::runtime_error>([&] { p.buy("AAA", 11, 10.0); }),
          "buy throws on insufficient cash");
    check(near(p.cash(), 100.0) && p.positions().empty() && p.transactions().empty(),
          "a rejected buy changes nothing");

    check(test::throws<std::runtime_error>([&] { p.sell("AAA", 1, 10.0); }),
          "sell throws when there is no position");
    p.buy("AAA", 2, 10.0);
    check(test::throws<std::runtime_error>([&] { p.sell("AAA", 3, 10.0); }),
          "sell throws on insufficient shares");
    check(positionOf(p, "AAA")->quantity == 2, "a rejected sell changes nothing");

    check(test::throws<std::invalid_argument>([&] { p.buy("AAA", 0, 10.0); }), "zero quantity is rejected");
    check(test::throws<std::invalid_argument>([&] { p.buy("AAA", -1, 10.0); }), "negative quantity is rejected");
    check(test::throws<std::invalid_argument>([&] { p.buy("AAA", 1, 0.0); }), "zero price is rejected");
}

void testRevert() {
    PortfolioManager p(1000.0);
    p.buy("AAA", 10, 10.0);
    p.buy("AAA", 10, 20.0);
    // Copy: revert() erases the original from the history.
    Transaction second = p.transactions().back();
    p.revert(second);
    // Non-owning view into the portfolio; re-fetched after every trade because trades reallocate.
    const Position* pos = positionOf(p, "AAA");
    check(pos != nullptr && pos->quantity == 10 && near(pos->avgCost, 10.0) && near(p.cash(), 900.0),
          "reverting a buy restores shares, average cost and cash");

    p.sell("AAA", 10, 50.0);
    check(positionOf(p, "AAA") == nullptr, "sold out");
    p.revert(p.transactions().back());
    pos = positionOf(p, "AAA");
    check(pos != nullptr && pos->quantity == 10 && near(pos->avgCost, 10.0) && near(p.cash(), 900.0),
          "reverting a sell-out brings back the position with its old average cost");

    Transaction never{Side::Buy, "ZZZ", 1, 1.0};
    check(test::throws<std::invalid_argument>([&] { p.revert(never); }),
          "reverting a trade that is not in the history throws");

    // Reverting the buy would leave the later sell selling shares it never had.
    PortfolioManager q(1000.0);
    q.buy("AAA", 5, 10.0);
    Transaction firstBuy = q.transactions().back();
    q.sell("AAA", 5, 10.0);
    check(test::throws<std::runtime_error>([&] { q.revert(firstBuy); }),
          "a revert that breaks later trades is refused");
    check(q.transactions().size() == 2 && near(q.cash(), 1000.0), "a refused revert changes nothing");
}

void testRestoreAndValue() {
    PortfolioManager p(500.0);
    p.restore(1000.0, {{Side::Buy, "AAA", 10, 10.0}, {Side::Sell, "AAA", 4, 15.0}});
    check(near(p.startingCash(), 1000.0) && near(p.cash(), 960.0), "restore replays the trades");
    check(positionOf(p, "AAA") != nullptr && positionOf(p, "AAA")->quantity == 6, "restore rebuilds positions");

    // A hand-edited transactions file with a bad quantity or price must be rejected, not replayed.
    PortfolioManager bad(1000.0);
    check(test::throws<std::runtime_error>([&] { bad.restore(1000.0, {{Side::Sell, "AAA", -5, 10.0}}); }),
          "restore rejects a negative quantity");
    check(test::throws<std::runtime_error>([&] { bad.restore(1000.0, {{Side::Buy, "AAA", 1, -10.0}}); }),
          "restore rejects a negative price");
    check(bad.transactions().empty() && near(bad.cash(), 1000.0), "a rejected restore changes nothing");

    PortfolioManager allIn(100.0);
    allIn.buy("AAA", 3, 100.0 / 3.0);
    check(allIn.cash() >= 0.0, "spending all the cash never leaves negative cash");

    MarketDataService market(std::make_unique<OneQuoteSource>());
    market.load();
    check(near(p.totalValue(market), 960.0 + 6 * 12.0), "total value is cash plus shares at the last price");
}

// Test double for the Observer pattern: counts notifications.
class CountingObserver : public IObserver {
public:
    void onPortfolioChanged() override { ++count; }
    int count = 0;
};

void testObservers() {
    PortfolioManager p(1000.0);
    CountingObserver a;
    CountingObserver b;
    // Raw pointers: the stack observers outlive their use here; the portfolio does not own them.
    p.addObserver(&a);
    p.addObserver(&b);
    p.addObserver(&a);  // adding twice must not double-notify

    p.buy("AAA", 1, 10.0);
    check(a.count == 1 && b.count == 1, "a buy notifies every observer once");

    try {
        p.buy("AAA", 1000, 10.0);
    } catch (const std::runtime_error&) {
    }
    check(a.count == 1, "a rejected trade does not notify");

    p.revert(p.transactions().back());
    check(a.count == 2 && b.count == 2, "a revert notifies");

    p.removeObserver(&b);
    p.buy("AAA", 1, 10.0);
    check(a.count == 3 && b.count == 2, "a removed observer is not notified");
    p.removeObserver(&b);  // removing twice is harmless
    p.removeObserver(&a);
}

void testWatchlists() {
    WatchlistManager w;
    w.createList("tech");
    check(w.hasList("tech") && w.symbols("tech").empty(), "createList makes an empty list");
    check(test::throws<std::invalid_argument>([&] { w.createList("tech"); }), "duplicate list name is rejected");
    check(test::throws<std::invalid_argument>([&] { w.createList(""); }), "empty list name is rejected");

    w.addSymbol("tech", "AAPL");
    w.addSymbol("tech", "MSFT");
    w.addSymbol("tech", "NVDA");
    check(test::throws<std::invalid_argument>([&] { w.addSymbol("tech", "MSFT"); }), "duplicate symbol is rejected");
    check(test::throws<std::out_of_range>([&] { w.addSymbol("nope", "AAPL"); }), "unknown list is rejected");

    w.pinSymbol("tech", "NVDA");
    check(w.symbols("tech") == std::vector<std::string>({"NVDA", "AAPL", "MSFT"}), "pin moves a symbol to the front");
    w.moveSymbol("tech", "NVDA", 2);
    check(w.symbols("tech") == std::vector<std::string>({"AAPL", "MSFT", "NVDA"}), "moveSymbol puts it at an index");

    w.removeSymbol("tech", "AAPL");
    check(w.symbols("tech") == std::vector<std::string>({"MSFT", "NVDA"}), "removeSymbol removes it");
    check(test::throws<std::invalid_argument>([&] { w.removeSymbol("tech", "AAPL"); }), "removing a missing symbol throws");

    w.createList("banks");
    check(w.listNames() == std::vector<std::string>({"banks", "tech"}), "listNames is sorted");
    w.removeList("banks");
    check(!w.hasList("banks"), "removeList removes it");
}

void testStorageRoundTrip() {
    const std::string dir = std::string(TERMINAL_LITE_ROOT) + "/build/test_user";
    std::filesystem::remove_all(dir);
    StorageRepository repo(dir);

    // First run: no files yet, so loading leaves everything empty.
    WatchlistManager emptyLists;
    PortfolioManager fresh(1000.0);
    repo.loadWatchlists(emptyLists);
    repo.loadPortfolio(fresh);
    check(emptyLists.listNames().empty() && near(fresh.cash(), 1000.0), "missing files mean a first run");

    WatchlistManager lists;
    lists.createList("tech");
    lists.addSymbol("tech", "NVDA");
    lists.addSymbol("tech", "AAPL");
    lists.createList("empty");
    PortfolioManager p(1000.0);
    p.buy("AAA", 10, 10.0);
    p.sell("AAA", 3, 12.5);
    repo.saveWatchlists(lists);
    repo.savePortfolio(p);

    WatchlistManager loadedLists;
    PortfolioManager loaded(1.0);
    repo.loadWatchlists(loadedLists);
    repo.loadPortfolio(loaded);
    check(loadedLists.symbols("tech") == std::vector<std::string>({"NVDA", "AAPL"}), "watchlist order survives");
    check(loadedLists.hasList("empty") && loadedLists.symbols("empty").empty(), "an empty list survives");
    check(near(loaded.cash(), p.cash()) && loaded.transactions().size() == 2, "portfolio survives");
    check(near(loaded.startingCash(), 1000.0), "starting cash survives");

    // An empty (0-byte) file, as left by a crash before the first save, counts as a first run.
    const std::string emptyDir = dir + "_empty";
    std::filesystem::remove_all(emptyDir);
    std::filesystem::create_directories(emptyDir);
    std::ofstream(emptyDir + "/watchlists.csv");
    std::ofstream(emptyDir + "/portfolio.csv");
    std::ofstream(emptyDir + "/transactions.csv");
    StorageRepository emptyRepo(emptyDir);
    WatchlistManager fromEmpty;
    PortfolioManager portfolioFromEmpty(1000.0);
    emptyRepo.loadWatchlists(fromEmpty);
    emptyRepo.loadPortfolio(portfolioFromEmpty);
    check(fromEmpty.listNames().empty() && near(portfolioFromEmpty.cash(), 1000.0),
          "empty user files are treated as a first run");

    // Trades with no portfolio.csv means the summary was lost: an error, not a first run.
    const std::string orphanDir = dir + "_orphan";
    std::filesystem::remove_all(orphanDir);
    std::filesystem::create_directories(orphanDir);
    std::ofstream(orphanDir + "/transactions.csv") << "side,symbol,quantity,price\nbuy,AAA,1,10\n";
    StorageRepository orphanRepo(orphanDir);
    PortfolioManager orphan(1000.0);
    check(test::throws<std::runtime_error>([&] { orphanRepo.loadPortfolio(orphan); }),
          "trades without portfolio.csv are an error");

    // A hand-edited cash value that disagrees with the trades is caught.
    std::ofstream(dir + "/portfolio.csv") << "starting_cash,cash\n1000.00,5.00\n";
    PortfolioManager tampered(1.0);
    check(test::throws<std::runtime_error>([&] { repo.loadPortfolio(tampered); }),
          "cash that does not match the trades is an error");
}

}  // namespace

void runPortfolioTests() {
    testBuyAndSell();
    testRejectedTrades();
    testRevert();
    testRestoreAndValue();
    testObservers();
    testWatchlists();
    testStorageRoundTrip();
}
