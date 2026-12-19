// Owner: Adib Rouf
#include "storage/LiveResearchSource.h"

#include <cctype>
#include <stdexcept>
#include <utility>

#include "storage/LiveDataSource.h"
#include "storage/Process.h"

namespace {

std::string toUpper(std::string text) {
    for (char& c : text) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return text;
}

}  // namespace

// By value then moved: the object keeps its own copies with no extra copying.
LiveResearchSource::LiveResearchSource(std::string python, std::string script, std::string cacheDir)
    : python_(std::move(python)), script_(std::move(script)), cacheDir_(std::move(cacheDir)) {}

std::string LiveResearchSource::pathFor(const std::string& kind, const std::string& symbol) const {
    const std::string folder = symbol.empty() ? "market" : toUpper(symbol);
    return cacheDir_ + "/research/" + folder + "/" + kind + ".tsv";
}

std::vector<csv::Row> LiveResearchSource::fetch(const std::string& kind, const std::string& symbol,
                                                const csv::Row& header) {
    std::vector<std::string> args = {kind, cacheDir_};
    if (!symbol.empty()) {
        // The symbol becomes a shell argument and a folder name, so check it first.
        if (!LiveDataSource::isValidSymbol(symbol)) {
            throw std::runtime_error("not a valid symbol: " + symbol);
        }
        args.push_back(toUpper(symbol));
    }
    process::runScript(python_, script_, args);
    return csv::readFile(pathFor(kind, symbol), header, '\t');
}

// ---- Phase 6 ----------------------------------------------------------------

CompanyProfile LiveResearchSource::profile(const std::string& /*symbol*/) {
    throw std::runtime_error("DES is not built yet (phase 6)");
}

std::vector<PriceBar> LiveResearchSource::priceBars(const std::string& /*symbol*/) {
    throw std::runtime_error("HP is not built yet (phase 6)");
}

std::vector<NewsItem> LiveResearchSource::news(const std::string& /*symbol*/) {
    throw std::runtime_error("CN is not built yet (phase 6)");
}

// ---- Phase 7 ----------------------------------------------------------------

// Phase 7 helpers. Unnamed outer namespace: they are private to this file.
namespace {
namespace phase7 {

// An empty field means Yahoo did not have the number, which is not the same as 0.
std::optional<double> optionalNumber(const std::string& field, const std::string& path, int line) {
    if (field.empty()) {
        return std::nullopt;
    }
    return csv::toDouble(field, path, line);
}

// indices.tsv and mostactive.tsv share the quotes.tsv columns.
const csv::Row kQuoteHeader = {"symbol", "name", "last", "prev_close"};

// Turns symbol, name, last, prev_close rows into quotes. Row i is on line i + 2.
std::vector<Quote> parseQuotes(const std::vector<csv::Row>& rows, const std::string& path) {
    std::vector<Quote> quotes;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const csv::Row& r = rows[i];
        const int line = static_cast<int>(i) + 2;
        quotes.push_back({r[0], r[1], csv::toDouble(r[2], path, line), csv::toDouble(r[3], path, line)});
    }
    return quotes;
}

}  // namespace phase7
}  // namespace

std::vector<FinancialYear> LiveResearchSource::financials(const std::string& symbol) {
    const std::vector<csv::Row> rows =
        fetch("financials", symbol, {"year", "revenue", "net_income", "eps"});
    const std::string path = pathFor("financials", symbol);
    std::vector<FinancialYear> years;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const csv::Row& r = rows[i];
        const int line = static_cast<int>(i) + 2;
        FinancialYear year;
        year.year = r[0];
        year.revenue = phase7::optionalNumber(r[1], path, line);
        year.netIncome = phase7::optionalNumber(r[2], path, line);
        year.eps = phase7::optionalNumber(r[3], path, line);
        years.push_back(year);
    }
    if (years.empty()) {
        throw std::runtime_error("no financial statements for " + symbol);
    }
    return years;
}

AnalystSummary LiveResearchSource::analysts(const std::string& symbol) {
    const std::vector<csv::Row> rows =
        fetch("analysts", symbol,
              {"symbol", "strong_buy", "buy", "hold", "sell", "strong_sell", "recommendation",
               "target_mean", "target_high", "target_low", "current"});
    const std::string path = pathFor("analysts", symbol);
    if (rows.size() != 1) {
        throw std::runtime_error(path + ": expected one row of analyst data");
    }
    const csv::Row& r = rows[0];
    const int line = 2;
    AnalystSummary summary;
    summary.symbol = r[0];
    summary.strongBuy = csv::toInt(r[1], path, line);
    summary.buy = csv::toInt(r[2], path, line);
    summary.hold = csv::toInt(r[3], path, line);
    summary.sell = csv::toInt(r[4], path, line);
    summary.strongSell = csv::toInt(r[5], path, line);
    summary.recommendation = r[6];
    summary.targetMean = phase7::optionalNumber(r[7], path, line);
    summary.targetHigh = phase7::optionalNumber(r[8], path, line);
    summary.targetLow = phase7::optionalNumber(r[9], path, line);
    summary.current = phase7::optionalNumber(r[10], path, line);
    return summary;
}

std::vector<Quote> LiveResearchSource::indices() {
    const std::vector<csv::Row> rows = fetch("indices", "", phase7::kQuoteHeader);
    return phase7::parseQuotes(rows, pathFor("indices", ""));
}

std::vector<Quote> LiveResearchSource::mostActive() {
    const std::vector<csv::Row> rows = fetch("mostactive", "", phase7::kQuoteHeader);
    return phase7::parseQuotes(rows, pathFor("mostactive", ""));
}
