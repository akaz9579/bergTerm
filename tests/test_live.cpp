// Owner: Adib Rouf
// Tests for live data without the network: the process runner, the input
// checks, LiveDataSource driven by tests/fake_fetch.sh, the fallback decorator,
// and MarketDataService::refresh/ensure.
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "TestRunner.h"
#include "core/IDataSource.h"
#include "core/MarketDataService.h"
#include "storage/FallbackDataSource.h"
#include "storage/LiveDataSource.h"
#include "storage/Process.h"

using test::check;

namespace {

const std::string kRoot = TERMINAL_LITE_ROOT;

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

std::string errorMessage(const std::function<void()>& f) {
    try {
        f();
    } catch (const std::exception& e) {
        return e.what();
    }
    return "";
}

// LiveDataSource running the fake script with sh instead of Python.
LiveDataSource fakeLive(const std::string& cacheName) {
    std::string cache = kRoot + "/build/" + cacheName;
    std::filesystem::remove_all(cache);
    return LiveDataSource("sh", kRoot + "/tests/fake_fetch.sh", cache, {"AAA", "BBB"});
}

// Test double whose prices can be changed between calls, to check refresh().
class ChangingSource : public IDataSource {
public:
    std::vector<Quote> loadQuotes() override { return {{"AAA", "Alpha", price, 1.0}}; }
    PriceHistory loadHistory(const std::string& symbol) override {
        ++historyLoads;
        return PriceHistory(symbol, {{"2026-12-18", price}});
    }
    std::vector<Quote> fetchQuotes(const std::vector<std::string>& symbols) override {
        std::vector<Quote> found;
        for (const std::string& s : symbols) {
            if (s == "AAA" || s == "NEW") {
                found.push_back({s, s + " Co", price, 1.0});
            }
        }
        return found;
    }
    std::vector<SearchResult> search(const std::string& query) override {
        return {{query, "Match", "TEST"}};
    }
    std::string label() const override { return "changing"; }
    double price = 10.0;
    int historyLoads = 0;
};

// Test double that always fails, like the live source with no internet.
class BrokenSource : public ChangingSource {
public:
    std::vector<Quote> loadQuotes() override { throw std::runtime_error("live data: offline"); }
    std::string label() const override { return "broken"; }
};

void testProcess() {
    check(process::shellQuote("abc") == "'abc'", "shellQuote wraps in single quotes");
    check(process::shellQuote("it's") == "'it'\\''s'", "shellQuote escapes a single quote");

    process::Result r = process::run({"sh", "-c", "echo hi; exit 3"});
    check(r.exitCode == 3, "run reports the exit code");
    check(r.output == "hi\n", "run captures the output");

    // The quoting means this is one argument to echo, not a second command.
    r = process::run({"echo", "x; echo injected"});
    check(r.output == "x; echo injected\n", "an argument cannot add a shell command");

    check(process::lastLine("a\nb\n\n") == "b", "lastLine skips trailing blank lines");
    check(process::lastLine("") == "", "lastLine of nothing is empty");
}

void testInputChecks() {
    check(LiveDataSource::isValidSymbol("AAPL"), "AAPL is a valid symbol");
    check(LiveDataSource::isValidSymbol("BRK-B"), "BRK-B is a valid symbol");
    check(LiveDataSource::isValidSymbol("^GSPC"), "^GSPC is a valid symbol");
    check(LiveDataSource::isValidSymbol("SHOP.TO"), "SHOP.TO is a valid symbol");
    check(!LiveDataSource::isValidSymbol(""), "an empty symbol is refused");
    check(!LiveDataSource::isValidSymbol("AAPL;rm"), "a semicolon is refused");
    check(!LiveDataSource::isValidSymbol("A B"), "a space in a symbol is refused");
    check(!LiveDataSource::isValidSymbol("ABCDEFGHIJKLMNOP"), "a 16-character symbol is refused");
    check(LiveDataSource::isValidQuery("Johnson & Johnson"), "a query with & and spaces is valid");
    check(!LiveDataSource::isValidQuery("apple`id`"), "a backtick in a query is refused");
    check(!LiveDataSource::isValidQuery("$(ls)"), "a $( in a query is refused");
}

void testLiveDataSource() {
    LiveDataSource live = fakeLive("t_live_cache");
    std::vector<Quote> quotes = live.loadQuotes();
    check(quotes.size() == 2, "loadQuotes fetches the start symbols");
    check(!quotes.empty() && quotes[0].name == "AAA, Inc." && quotes[0].last == 110.5 &&
              quotes[0].prevClose == 100.0,
          "a quote with a comma in its name is read from the tab file");

    PriceHistory h = live.loadHistory("AAA");
    check(h.points().size() == 2 && h.points().back().close == 110.5, "history is read from the cache");

    check(live.loadHistory("aaa").points().size() == 2, "history finds the upper-case file for aaa");
    PriceHistory fetched = live.loadHistory("ZZZ");  // no cache file yet, so it fetches first
    check(fetched.points().size() == 2, "history for an unfetched symbol is fetched first");

    std::string msg = errorMessage([&] { live.fetchQuotes({"FAIL"}); });
    check(msg == "live data: no data for FAIL",
          "a failed fetch reports the script's error line, not its noise: " + msg);

    check(test::throws<std::invalid_argument>([&] { live.fetchQuotes({"AA;rm -rf ~"}); }),
          "a bad symbol is refused before the script runs");
    check(live.fetchQuotes({"AAA", "A;B"}).size() == 1,
          "an invalid symbol among valid ones is left out, not a reason to fetch nothing");
    check(test::throws<std::invalid_argument>([&] { live.search("a|b"); }),
          "a bad query is refused before the script runs");

    std::vector<SearchResult> results = live.search("alpha");
    check(results.size() == 2 && results[0].name == "Alpha, Inc." && results[0].exchange == "NASDAQ",
          "search reads the results file");
    check(contains(live.label(), "Live"), "the live label says live");
}

void testMissingInterpreter() {
    LiveDataSource live("no-such-python-here", kRoot + "/tests/fake_fetch.sh", kRoot + "/build/t_nopy",
                        {"AAA"});
    std::string msg = errorMessage([&] { live.loadQuotes(); });
    check(contains(msg, "live data:"), "a missing interpreter is a live data error: " + msg);
}

void testFallback() {
    FallbackDataSource ok(std::make_unique<ChangingSource>(), std::make_unique<BrokenSource>());
    check(ok.loadQuotes().size() == 1 && ok.label() == "changing", "a working primary is used");

    FallbackDataSource fallback(std::make_unique<BrokenSource>(), std::make_unique<ChangingSource>());
    std::vector<Quote> quotes = fallback.loadQuotes();
    check(quotes.size() == 1, "a failing primary falls back to the backup");
    check(contains(fallback.label(), "changing") && contains(fallback.label(), "offline"),
          "the label names the backup and why: " + fallback.label());
    check(fallback.search("X").size() == 1, "after falling back, search goes to the backup");
}

void testRefreshAndEnsure() {
    auto source = std::make_unique<ChangingSource>();
    ChangingSource* view = source.get();  // non-owning, valid while the service lives
    MarketDataService market(std::move(source));
    market.load();

    market.history("AAA");
    view->price = 20.0;
    check(market.refreshAll() == 1, "refreshAll fetches every loaded symbol");
    check(market.find("AAA") != nullptr && market.find("AAA")->last == 20.0, "refresh replaces the price");
    market.history("AAA");
    check(view->historyLoads == 2, "refresh drops the cached history so the chart reloads");

    check(market.find("NEW") == nullptr, "NEW is not loaded at first");
    const Quote* q = market.ensure("NEW");
    check(q != nullptr && q->name == "NEW Co", "ensure loads a symbol the source knows");
    check(market.ensure("NOPE") == nullptr, "ensure returns nullptr when the source does not know it");
    check(market.search("").size() == 2, "ensure adds the new quote to the loaded list");
    check(market.lookup("tsla").size() == 1, "lookup asks the source");
    check(market.sourceLabel() == "changing", "sourceLabel comes from the source");
}

}  // namespace

void runLiveTests() {
    testProcess();
    testInputChecks();
    testLiveDataSource();
    testMissingInterpreter();
    testFallback();
    testRefreshAndEnsure();
}
