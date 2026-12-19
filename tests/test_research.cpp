// Owner: Adib Rouf
// Tests for the shared research layer: ResearchService caching and the
// offline source. Phase-specific parsing is in test_research6/7.cpp.
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "TestRunner.h"
#include "core/IResearchSource.h"
#include "core/ResearchService.h"
#include "storage/OfflineResearchSource.h"

using test::check;

namespace {

// Test double that counts calls and can be told to fail.
class CountingResearch : public IResearchSource {
public:
    CompanyProfile profile(const std::string& symbol) override {
        ++calls;
        if (fail) {
            throw std::runtime_error("live data: offline");
        }
        CompanyProfile p;
        p.symbol = symbol;
        p.name = symbol + " Co";
        return p;
    }
    std::vector<PriceBar> priceBars(const std::string&) override { ++calls; return {PriceBar{}}; }
    std::vector<NewsItem> news(const std::string&) override { ++calls; return {}; }
    std::vector<FinancialYear> financials(const std::string&) override { ++calls; return {}; }
    AnalystSummary analysts(const std::string&) override { ++calls; return {}; }
    std::vector<Quote> indices() override { ++calls; return {{"^GSPC", "S&P 500", 1.0, 1.0}}; }
    std::vector<Quote> mostActive() override { ++calls; return {}; }
    int calls = 0;
    bool fail = false;
};

void testCaching() {
    auto source = std::make_unique<CountingResearch>();
    CountingResearch* view = source.get();  // non-owning, valid while the service lives
    ResearchService research(std::move(source));

    const CompanyProfile& a = research.profile("AAA");
    const CompanyProfile& b = research.profile("AAA");
    check(&a == &b && view->calls == 1, "profile is fetched once and cached");
    check(a.name == "AAA Co", "the cached profile has the fetched data");
    research.profile("BBB");
    check(view->calls == 2, "a different symbol is fetched separately");

    research.indices();
    research.indices();
    check(view->calls == 3, "market-wide lists are cached too");

    research.clear();
    research.profile("AAA");
    check(view->calls == 4, "clear() makes the next request fetch again");
}

void testFailureIsNotCached() {
    auto source = std::make_unique<CountingResearch>();
    CountingResearch* view = source.get();
    ResearchService research(std::move(source));
    view->fail = true;
    check(test::throws<std::runtime_error>([&] { research.profile("AAA"); }),
          "a failed fetch throws runtime_error");
    view->fail = false;
    check(research.profile("AAA").name == "AAA Co", "after a failure, the next call tries again");
}

void testOffline() {
    OfflineResearchSource offline;
    std::string msg;
    try {
        offline.profile("AAPL");
    } catch (const std::runtime_error& e) {
        msg = e.what();
    }
    check(msg.find("DES needs live data") == 0, "offline DES says it needs live data: " + msg);
    check(test::throws<std::runtime_error>([&] { offline.mostActive(); }), "offline MKT throws");
}

}  // namespace

void runResearchTests() {
    testCaching();
    testFailureIsNotCached();
    testOffline();
}
