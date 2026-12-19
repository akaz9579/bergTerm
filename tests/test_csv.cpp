// Owner: Adib Rouf
// Tests for Csv, CsvDataSource and MarketDataService.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "TestRunner.h"
#include "core/IDataSource.h"
#include "core/MarketDataService.h"
#include "core/Quote.h"
#include "storage/Csv.h"
#include "storage/CsvDataSource.h"

using test::check;

namespace {

// Writes text to a scratch file and returns its path.
std::string writeTemp(const std::string& name, const std::string& contents) {
    std::string path = std::string(TERMINAL_LITE_ROOT) + "/build/" + name;
    std::ofstream out(path);
    out << contents;
    return path;
}

// Returns the message of the runtime_error that f throws, or "" if it does not throw one.
std::string errorMessage(const std::function<void()>& f) {
    try {
        f();
    } catch (const std::runtime_error& e) {
        return e.what();
    }
    return "";
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

// Test double for the Strategy pattern: MarketDataService cannot tell it apart
// from CsvDataSource, which is the point of the IDataSource interface.
class FakeDataSource : public IDataSource {
public:
    std::vector<Quote> loadQuotes() override {
        return {{"AAA", "Alpha", 10.0, 9.0}, {"ABC", "Abc Co", 20.0, 21.0}, {"XYZ", "Xyz Co", 5.0, 5.0}};
    }
    PriceHistory loadHistory(const std::string& symbol) override {
        ++historyLoads;
        return PriceHistory(symbol, {{"2026-01-01", 1.0}, {"2026-01-02", 2.0}});
    }
    std::vector<Quote> fetchQuotes(const std::vector<std::string>& /*symbols*/) override { return {}; }
    std::vector<SearchResult> search(const std::string& /*query*/) override { return {}; }
    std::string label() const override { return "fake"; }
    int historyLoads = 0;
};

void testSplitLine() {
    check(csv::splitLine("a,b,c") == csv::Row({"a", "b", "c"}), "splitLine splits on commas");
    check(csv::splitLine("a,,c") == csv::Row({"a", "", "c"}), "splitLine keeps empty middle fields");
    check(csv::splitLine("a,b,") == csv::Row({"a", "b", ""}), "splitLine keeps a trailing empty field");
    check(csv::splitLine("one") == csv::Row({"one"}), "splitLine with no comma gives one field");
    check(csv::splitLine("a,b\r") == csv::Row({"a", "b"}), "splitLine drops a Windows \\r");
}

void testReadFile() {
    std::string good = writeTemp("t_good.csv", "x,y\n1,2\n3,4\n");
    std::vector<csv::Row> rows = csv::readFile(good, {"x", "y"});
    check(rows.size() == 2 && rows[1] == csv::Row({"3", "4"}), "readFile returns rows after the header");

    std::string blankEnd = writeTemp("t_blank.csv", "x,y\n1,2\n\n");
    check(csv::readFile(blankEnd, {"x", "y"}).size() == 1, "readFile skips blank lines");

    // A blank line in the middle would shift every later line number, so it is an error.
    std::string blankMiddle = writeTemp("t_blank_mid.csv", "x,y\n1,2\n\n3,4\n");
    std::string blankMsg = errorMessage([&] { csv::readFile(blankMiddle, {"x", "y"}); });
    check(contains(blankMsg, "t_blank_mid.csv:3"), "blank middle line error names line 3: " + blankMsg);

    std::string badHeader = writeTemp("t_header.csv", "x,z\n1,2\n");
    std::string msg = errorMessage([&] { csv::readFile(badHeader, {"x", "y"}); });
    check(contains(msg, "t_header.csv:1"), "wrong header error names file and line 1: " + msg);

    std::string shortRow = writeTemp("t_short.csv", "x,y\n1,2\n3\n");
    msg = errorMessage([&] { csv::readFile(shortRow, {"x", "y"}); });
    check(contains(msg, "t_short.csv:3"), "short row error names file and line 3: " + msg);

    msg = errorMessage([] { csv::readFile("/no/such/file.csv", {"x"}); });
    check(contains(msg, "/no/such/file.csv"), "missing file error names the file: " + msg);

    std::string empty = writeTemp("t_empty.csv", "");
    msg = errorMessage([&] { csv::readFile(empty, {"x"}); });
    check(contains(msg, "t_empty.csv"), "empty file is an error: " + msg);
}

void testWriteFile() {
    std::string path = std::string(TERMINAL_LITE_ROOT) + "/build/t_write.csv";
    csv::writeFile(path, {"a", "b"}, {{"1", "2"}, {"3", "4"}});
    std::vector<csv::Row> rows = csv::readFile(path, {"a", "b"});
    check(rows.size() == 2 && rows[0] == csv::Row({"1", "2"}), "writeFile output reads back");
}

void testTabDelimiter() {
    check(csv::splitLine("AAPL\tApple, Inc.\t1.5", '\t') == csv::Row({"AAPL", "Apple, Inc.", "1.5"}),
          "splitLine with a tab keeps commas inside a field");
    check(csv::splitLine("a\t", '\t') == csv::Row({"a", ""}), "splitLine keeps a final empty tab field");
    std::string path = std::string(TERMINAL_LITE_ROOT) + "/build/t_tabs.tsv";
    std::ofstream(path) << "symbol\tname\nKO\tCoca-Cola Company (The), Inc.\n";
    std::vector<csv::Row> rows = csv::readFile(path, {"symbol", "name"}, '\t');
    check(rows.size() == 1 && rows[0][1] == "Coca-Cola Company (The), Inc.", "readFile reads a tab file");
    std::remove(path.c_str());
}

void testNumbers() {
    check(csv::toDouble("12.5", "f.csv", 2) == 12.5, "toDouble parses 12.5");
    check(csv::toInt("42", "f.csv", 2) == 42, "toInt parses 42");
    std::string msg = errorMessage([] { csv::toDouble("12x", "f.csv", 7); });
    check(contains(msg, "f.csv:7"), "toDouble rejects 12x with file and line: " + msg);
    msg = errorMessage([] { csv::toDouble("", "f.csv", 3); });
    check(contains(msg, "f.csv:3"), "toDouble rejects an empty field: " + msg);
    msg = errorMessage([] { csv::toDouble("nan", "f.csv", 4); });
    check(contains(msg, "f.csv:4"), "toDouble rejects nan: " + msg);
    msg = errorMessage([] { csv::toDouble("inf", "f.csv", 5); });
    check(contains(msg, "f.csv:5"), "toDouble rejects inf: " + msg);
    msg = errorMessage([] { csv::toInt("4.5", "f.csv", 9); });
    check(contains(msg, "f.csv:9"), "toInt rejects 4.5: " + msg);
}

void testQuoteMath() {
    Quote q{"TEST", "Test Co", 110.0, 100.0};
    check(q.changePct() > 9.99 && q.changePct() < 10.01, "changePct is +10% for 100 -> 110");
    Quote flat{"ZERO", "Zero Co", 5.0, 0.0};
    check(flat.changePct() == 0.0, "changePct is 0 when prevClose is 0");
}

void testCsvDataSourceOnSampleData() {
    CsvDataSource source(std::string(TERMINAL_LITE_ROOT) + "/data");
    std::vector<Quote> quotes = source.loadQuotes();
    check(quotes.size() >= 8, "sample data has at least 8 quotes");
    for (const Quote& q : quotes) {
        PriceHistory h = source.loadHistory(q.symbol);
        check(h.points().size() >= 60, q.symbol + " has 60+ days of history");
        check(!h.points().empty() && h.points().back().close == q.last,
              q.symbol + " last quote matches the newest close");
        check(h.points().size() >= 2 && h.points()[h.points().size() - 2].close == q.prevClose,
              q.symbol + " previous close matches the second-newest close");
    }
    std::string msg = errorMessage([&] { source.loadHistory("NOPE"); });
    check(contains(msg, "NOPE"), "missing history file is an error naming the symbol: " + msg);
}

void testHeaderOnlyQuotes() {
    std::string dir = std::string(TERMINAL_LITE_ROOT) + "/build/t_data_empty";
    std::filesystem::create_directories(dir);
    std::ofstream(dir + "/quotes.csv") << "symbol,name,last,prev_close\n";
    CsvDataSource source(dir);
    check(source.loadQuotes().empty(), "a quotes file with only a header gives no quotes, not an error");
}

void testMarketDataService() {
    // unique_ptr: ownership of the fake moves into the service; keep a raw pointer to inspect it.
    auto fake = std::make_unique<FakeDataSource>();
    FakeDataSource* fakeView = fake.get();  // non-owning, valid while the service lives
    MarketDataService market(std::move(fake));

    check(market.find("AAA") == nullptr, "find returns nullptr before load()");
    market.load();

    const Quote* q = market.find("ABC");
    check(q != nullptr && q->name == "Abc Co", "find returns the quote");
    check(market.find("NOPE") == nullptr, "find returns nullptr for an unknown symbol");

    check(market.search("A").size() == 2, "search by prefix A finds AAA and ABC");
    check(market.search("a").size() == 2, "search ignores case");
    check(market.search("").size() == 3, "empty prefix returns every quote");

    const PriceHistory& h1 = market.history("AAA");
    const PriceHistory& h2 = market.history("AAA");
    check(&h1 == &h2 && fakeView->historyLoads == 1, "history is loaded once and cached");
    check(test::throws<std::out_of_range>([&] { market.history("NOPE"); }),
          "history throws out_of_range for an unknown symbol");
}

}  // namespace

void runCsvTests() {
    testSplitLine();
    testTabDelimiter();
    testReadFile();
    testWriteFile();
    testNumbers();
    testQuoteMath();
    testCsvDataSourceOnSampleData();
    testHeaderOnlyQuotes();
    testMarketDataService();
}
