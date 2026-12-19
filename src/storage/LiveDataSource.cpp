// Owner: Adib Rouf
#include "storage/LiveDataSource.h"

#include <cctype>
#include <filesystem>
#include <stdexcept>
#include <utility>

#include "storage/Csv.h"
#include "storage/Process.h"

namespace {

std::string toUpper(std::string text) {
    for (char& c : text) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return text;
}

}  // namespace

// All by value then moved: the object keeps its own copies with no extra copying.
LiveDataSource::LiveDataSource(std::string python, std::string script, std::string cacheDir,
                               std::vector<std::string> startSymbols)
    : python_(std::move(python)),
      script_(std::move(script)),
      cacheDir_(std::move(cacheDir)),
      startSymbols_(std::move(startSymbols)) {}

bool LiveDataSource::isValidSymbol(const std::string& symbol) {
    if (symbol.empty() || symbol.size() > 15) {
        return false;
    }
    for (char c : symbol) {
        bool ok = std::isalnum(static_cast<unsigned char>(c)) || c == '.' || c == '-' || c == '^' ||
                  c == '=';
        if (!ok) {
            return false;
        }
    }
    return true;
}

bool LiveDataSource::isValidQuery(const std::string& query) {
    if (query.empty() || query.size() > 40) {
        return false;
    }
    for (char c : query) {
        bool ok = std::isalnum(static_cast<unsigned char>(c)) || c == ' ' || c == '.' || c == '-' ||
                  c == '&';
        if (!ok) {
            return false;
        }
    }
    return true;
}

void LiveDataSource::runScript(const std::vector<std::string>& args) const {
    std::vector<std::string> command = {python_, script_};
    command.insert(command.end(), args.begin(), args.end());
    process::Result result = process::run(command);
    if (result.exitCode != 0) {
        std::string reason = process::lastLine(result.output);
        // "error: ..." comes from fetch.py; anything else (python not found, ...) is shown as is.
        if (reason.rfind("error: ", 0) == 0) {
            reason = reason.substr(7);
        }
        throw std::runtime_error("live data: " + (reason.empty() ? "fetch failed" : reason));
    }
}

std::vector<Quote> LiveDataSource::loadQuotes() {
    return fetchQuotes(startSymbols_);
}

std::vector<Quote> LiveDataSource::fetchQuotes(const std::vector<std::string>& symbols) {
    if (symbols.empty()) {
        return {};
    }
    std::vector<std::string> args = {"quotes", cacheDir_};
    std::string firstInvalid;
    for (const std::string& symbol : symbols) {
        if (isValidSymbol(symbol)) {
            args.push_back(toUpper(symbol));
        } else if (firstInvalid.empty()) {
            firstInvalid = symbol;  // left out, like any symbol the source does not know
        }
    }
    if (args.size() == 2) {
        // Nothing valid to fetch: say why instead of returning an empty list.
        throw std::invalid_argument("not a valid symbol: " + firstInvalid);
    }
    runScript(args);

    const std::string path = cacheDir_ + "/quotes.tsv";
    std::vector<csv::Row> rows = csv::readFile(path, {"symbol", "name", "last", "prev_close"}, '\t');
    std::vector<Quote> quotes;
    int line = 1;  // the header is line 1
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

PriceHistory LiveDataSource::loadHistory(const std::string& requested) {
    if (!isValidSymbol(requested)) {
        throw std::runtime_error("not a valid symbol: " + requested);
    }
    const std::string symbol = toUpper(requested);  // fetch.py names files in upper case
    const std::string path = cacheDir_ + "/history/" + symbol + ".tsv";
    if (!std::filesystem::exists(path)) {
        fetchQuotes({symbol});  // writes the history file as a side effect
    }
    std::vector<csv::Row> rows = csv::readFile(path, {"date", "close"}, '\t');
    std::vector<PricePoint> points;
    int line = 1;
    for (const csv::Row& row : rows) {
        ++line;
        points.push_back(PricePoint{row[0], csv::toDouble(row[1], path, line)});
    }
    return PriceHistory(symbol, std::move(points));
}

std::vector<SearchResult> LiveDataSource::search(const std::string& query) {
    if (!isValidQuery(query)) {
        throw std::invalid_argument("search may use only letters, digits, spaces, . - and &");
    }
    runScript({"search", cacheDir_, query});
    std::vector<csv::Row> rows =
        csv::readFile(cacheDir_ + "/search.tsv", {"symbol", "name", "exchange"}, '\t');
    std::vector<SearchResult> results;
    for (const csv::Row& row : rows) {
        results.push_back(SearchResult{row[0], row[1], row[2]});
    }
    return results;
}

std::string LiveDataSource::label() const {
    return "Live prices from Yahoo Finance, may be delayed";
}
