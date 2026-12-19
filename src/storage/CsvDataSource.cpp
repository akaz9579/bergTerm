// Owner: Adib Rouf
#include "storage/CsvDataSource.h"

#include <algorithm>
#include <cctype>
#include <utility>

#include "storage/Csv.h"

namespace {

std::string toUpper(std::string text) {
    for (char& c : text) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return text;
}

}  // namespace

// By value then moved: the object keeps its own copy of the string, with no extra copy.
CsvDataSource::CsvDataSource(std::string dataDir) : dataDir_(std::move(dataDir)) {}

std::vector<Quote> CsvDataSource::loadQuotes() {
    const std::string path = dataDir_ + "/quotes.csv";
    std::vector<csv::Row> rows = csv::readFile(path, {"symbol", "name", "last", "prev_close"});

    std::vector<Quote> quotes;
    int line = 1;  // the header is line 1, so the first row is line 2
    for (const csv::Row& row : rows) {
        ++line;
        Quote q;
        q.symbol = row[0];
        q.name = row[1];
        q.last = csv::toDouble(row[2], path, line);
        q.prevClose = csv::toDouble(row[3], path, line);
        quotes.push_back(q);
    }
    return quotes;
}

PriceHistory CsvDataSource::loadHistory(const std::string& symbol) {
    const std::string path = dataDir_ + "/history/" + symbol + ".csv";
    std::vector<csv::Row> rows = csv::readFile(path, {"date", "close"});

    std::vector<PricePoint> points;
    int line = 1;
    for (const csv::Row& row : rows) {
        ++line;
        points.push_back(PricePoint{row[0], csv::toDouble(row[1], path, line)});
    }
    // Move: hand the vector to PriceHistory instead of copying every point.
    return PriceHistory(symbol, std::move(points));
}

std::vector<Quote> CsvDataSource::fetchQuotes(const std::vector<std::string>& symbols) {
    std::vector<Quote> found;
    for (const Quote& q : loadQuotes()) {
        if (std::find(symbols.begin(), symbols.end(), q.symbol) != symbols.end()) {
            found.push_back(q);
        }
    }
    return found;
}

std::vector<SearchResult> CsvDataSource::search(const std::string& query) {
    const std::string wanted = toUpper(query);
    std::vector<SearchResult> results;
    for (const Quote& q : loadQuotes()) {
        bool symbolMatch = q.symbol.compare(0, wanted.size(), wanted) == 0;
        bool nameMatch = toUpper(q.name).find(wanted) != std::string::npos;
        if (symbolMatch || nameMatch) {
            results.push_back(SearchResult{q.symbol, q.name, "sample"});
        }
    }
    return results;
}

std::string CsvDataSource::label() const {
    return "Simulated sample data, not live prices";
}
