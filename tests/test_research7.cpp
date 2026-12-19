// Owner: Adib Rouf
// Phase 7 tests: parsing for FA, ANR and MKT. LiveResearchSource runs
// tests/fake_research7.sh instead of tools/fetch.py, so no network is needed.
#include <filesystem>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

#include "TestRunner.h"
#include "core/Research.h"
#include "storage/LiveResearchSource.h"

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

// The live research source running the fake script with sh, in a fresh cache folder.
LiveResearchSource fakeResearch() {
    const std::string cache = kRoot + "/build/t_research7";
    std::filesystem::remove_all(cache);
    return LiveResearchSource("sh", kRoot + "/tests/fake_research7.sh", cache);
}

void testFinancials() {
    LiveResearchSource source = fakeResearch();
    std::vector<FinancialYear> years = source.financials("aaa");
    check(years.size() == 2, "FA reads every year");
    check(years[0].year == "2026", "FA keeps the newest year first");
    check(years[0].revenue && *years[0].revenue == 478834000000.0, "FA reads revenue");
    check(years[0].netIncome && *years[0].netIncome == 132175000000.0, "FA reads net income");
    check(years[1].eps && *years[1].eps == 7.46, "FA reads diluted EPS");

    std::vector<FinancialYear> gaps = source.financials("GAPS");
    check(gaps.size() == 1 && gaps[0].revenue && *gaps[0].revenue == 1000.0,
          "FA reads the numbers that are there");
    check(!gaps[0].netIncome && !gaps[0].eps, "FA turns empty fields into nullopt, not 0");

    std::string junk = errorMessage([&] { source.financials("JUNK"); });
    check(contains(junk, "JUNK/financials.tsv:2"), "a bad number names the file and line: " + junk);
}

void testAnalysts() {
    LiveResearchSource source = fakeResearch();
    AnalystSummary a = source.analysts("AAA");
    check(a.symbol == "AAA", "ANR reads the symbol");
    check(a.strongBuy == 6 && a.buy == 20 && a.hold == 12 && a.sell == 3 && a.strongSell == 3,
          "ANR reads the five counts");
    check(a.recommendation == "buy", "ANR reads the recommendation");
    check(a.targetMean && *a.targetMean == 350.33, "ANR reads the mean target");
    check(a.targetHigh && *a.targetHigh == 425.0 && a.targetLow && *a.targetLow == 250.0,
          "ANR reads the high and low targets");
    check(a.current && *a.current == 337.76, "ANR reads the current price");

    AnalystSummary gaps = source.analysts("GAPS");
    check(gaps.buy == 1 && gaps.recommendation.empty(), "ANR allows an empty recommendation");
    check(!gaps.targetMean && !gaps.targetHigh && !gaps.targetLow && !gaps.current,
          "ANR turns empty targets into nullopt");
}

void testMarket() {
    LiveResearchSource source = fakeResearch();
    std::vector<Quote> indices = source.indices();
    check(indices.size() == 2, "MKT reads every index");
    check(indices[0].symbol == "^GSPC" && indices[0].name == "S&P 500", "MKT keeps index names");
    check(indices[1].last == 17.39 && indices[1].prevClose == 20.38, "MKT reads last and previous close");
    check(indices[1].changePct() < 0, "a falling index has a negative change");

    std::vector<Quote> active = source.mostActive();
    check(active.size() == 3 && active[0].symbol == "NVDA", "most active keeps Yahoo's order");
    check(active[1].name == "AT&T Inc.", "names with & survive the round trip");
}

void testFailures() {
    LiveResearchSource source = fakeResearch();
    std::string failed = errorMessage([&] { source.financials("FAIL"); });
    check(failed == "live data: no data for FAIL", "a failed fetch shows the script's error line: " + failed);
    check(test::throws<std::runtime_error>([&] { source.analysts("FAIL"); }), "ANR fails cleanly too");

    check(test::throws<std::runtime_error>([&] { source.financials("EMPTY"); }),
          "FA with no years is an error, not an empty screen");
    check(test::throws<std::runtime_error>([&] { source.analysts("TWO"); }),
          "ANR with more than one row is an error");
    std::string junkCount = errorMessage([&] { source.analysts("JUNK"); });
    check(contains(junkCount, "JUNK/analysts.tsv:2"), "a bad analyst count names the file and line: " + junkCount);

    std::string bad = errorMessage([&] { source.financials("AAA; rm -rf x"); });
    check(bad == "not a valid symbol: AAA; rm -rf x", "a bad symbol is refused before running anything");
    check(!std::filesystem::exists(kRoot + "/build/t_research7/research/AAA; rm -rf x"),
          "a refused symbol writes nothing");
}

}  // namespace

void runResearch7Tests() {
    testFinancials();
    testAnalysts();
    testMarket();
    testFailures();
}
