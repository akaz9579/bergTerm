// Owner: Adib Rouf
// Phase 6 tests: parsing the DES, HP and CN files written by tools/fetch.py,
// using tests/fake_research6.sh so no network is needed.
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

#include "TestRunner.h"
#include "storage/LiveResearchSource.h"
#include "ui/Format.h"

using test::check;

namespace {

const std::string kRoot = TERMINAL_LITE_ROOT;

LiveResearchSource fakeResearch() {
    std::string cache = kRoot + "/build/t_research6";
    std::filesystem::remove_all(cache);
    return LiveResearchSource("sh", kRoot + "/tests/fake_research6.sh", cache);
}

std::string errorMessage(const std::function<void()>& f) {
    try {
        f();
    } catch (const std::exception& e) {
        return e.what();
    }
    return "";
}

void testProfile() {
    LiveResearchSource research = fakeResearch();
    CompanyProfile p = research.profile("aaa");
    check(p.symbol == "aaa" && p.name == "Alpha, Inc.", "profile reads the name, comma and all");
    check(p.sector == "Technology" && p.summary == "Makes things, sells them.", "profile reads text fields");
    check(p.marketCap && *p.marketCap == 4908390023168.0, "profile reads a market cap over 2^32");
    check(!p.peRatio, "an empty P/E is missing, not 0");
    check(!p.beta, "a field the file leaves out is missing");
    check(p.dividendYield && *p.dividendYield == 0.33, "dividend yield is read as a percent");
    check(p.employees && *p.employees == 167000, "employees is read as a whole number");
}

void testBars() {
    LiveResearchSource research = fakeResearch();
    std::vector<PriceBar> bars = research.priceBars("AAA");
    check(bars.size() == 2, "bars reads every day");
    check(!bars.empty() && bars[0].date == "2026-12-18" && bars[0].close == 337.76, "newest day first");
    check(!bars.empty() && bars[0].volume == 3146100300LL, "a volume over 2^31 survives");
}

void testNews() {
    LiveResearchSource research = fakeResearch();
    std::vector<NewsItem> items = research.news("AAA");
    check(items.size() == 2 && items[0].title == "Alpha, Beta and you", "news keeps commas in titles");
    check(items.size() == 2 && items[1].link.empty(), "a story without a link has an empty link");
}

void testFailures() {
    LiveResearchSource research = fakeResearch();
    std::string msg = errorMessage([&] { research.profile("FAIL"); });
    check(msg == "live data: no profile for FAIL", "a failed fetch shows the script's reason: " + msg);
    msg = errorMessage([&] { research.news("A;B"); });
    check(msg.find("not a valid symbol") != std::string::npos, "a bad symbol is refused: " + msg);
}

void testCompact() {
    check(format::compact(4908390023168.0) == "4.91T", "compact shortens trillions");
    check(format::compact(146100300.0) == "146.10M", "compact shortens millions");
    check(format::compact(999996000.0) == "1.00B", "compact rounds up into the next unit, not 1000.00M");
    check(format::compact(999999.0) == "999,999", "compact keeps a whole number under a million");
    check(format::compact(999999.6) == "1.00M", "compact rounds 999,999.6 up to 1.00M");
    check(format::compact(0.0) == "0", "compact of zero");
    check(format::compact(-2500000000.0) == "-2.50B", "compact keeps the sign");
}

void testEdgeFiles() {
    LiveResearchSource research = fakeResearch();
    check(research.news("EMPTY").empty(), "a header-only news file is an empty list, not an error");
    check(research.priceBars("EMPTY").empty(), "a header-only bars file is an empty list");
    std::string msg = errorMessage([&] { research.profile("BADNUM"); });
    check(msg.find("profile.tsv:3") != std::string::npos, "a bad number names the file and line: " + msg);
}

}  // namespace

void runResearch6Tests() {
    testCompact();
    testEdgeFiles();
    testProfile();
    testBars();
    testNews();
    testFailures();
}
