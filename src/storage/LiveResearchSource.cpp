// Owner: Adib Rouf
#include "storage/LiveResearchSource.h"

#include <cctype>
#include <optional>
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

namespace phase6 {

// "" means Yahoo had no value, which is std::nullopt, not 0.
std::optional<double> optionalNumber(const std::string& field, const std::string& path, int line) {
    if (field.empty()) {
        return std::nullopt;
    }
    return csv::toDouble(field, path, line);
}

}  // namespace phase6

// profile.tsv is "field<TAB>value" rows, so a field Yahoo lacks is just an empty value
// and a field this code does not know is ignored.
CompanyProfile LiveResearchSource::profile(const std::string& symbol) {
    std::vector<csv::Row> rows = fetch("profile", symbol, {"field", "value"});
    const std::string path = pathFor("profile", symbol);
    CompanyProfile p;
    p.symbol = symbol;
    int line = 1;  // the header is line 1
    for (const csv::Row& row : rows) {
        ++line;
        const std::string& field = row[0];
        const std::string& value = row[1];
        if (field == "name") p.name = value;
        else if (field == "sector") p.sector = value;
        else if (field == "industry") p.industry = value;
        else if (field == "country") p.country = value;
        else if (field == "website") p.website = value;
        else if (field == "summary") p.summary = value;
        else if (field == "market_cap") p.marketCap = phase6::optionalNumber(value, path, line);
        else if (field == "pe") p.peRatio = phase6::optionalNumber(value, path, line);
        else if (field == "forward_pe") p.forwardPe = phase6::optionalNumber(value, path, line);
        else if (field == "dividend_yield") p.dividendYield = phase6::optionalNumber(value, path, line);
        else if (field == "beta") p.beta = phase6::optionalNumber(value, path, line);
        else if (field == "high_52w") p.week52High = phase6::optionalNumber(value, path, line);
        else if (field == "low_52w") p.week52Low = phase6::optionalNumber(value, path, line);
        else if (field == "employees" && !value.empty()) {
            p.employees = static_cast<long long>(csv::toDouble(value, path, line));
        }
    }
    return p;
}

std::vector<PriceBar> LiveResearchSource::priceBars(const std::string& symbol) {
    std::vector<csv::Row> rows =
        fetch("bars", symbol, {"date", "open", "high", "low", "close", "volume"});
    const std::string path = pathFor("bars", symbol);
    std::vector<PriceBar> bars;
    bars.reserve(rows.size());
    int line = 1;
    for (const csv::Row& row : rows) {
        ++line;
        PriceBar bar;
        bar.date = row[0];
        bar.open = csv::toDouble(row[1], path, line);
        bar.high = csv::toDouble(row[2], path, line);
        bar.low = csv::toDouble(row[3], path, line);
        bar.close = csv::toDouble(row[4], path, line);
        // Volumes pass 2 billion for busy stocks, more than an int holds, so read as double.
        bar.volume = static_cast<long long>(csv::toDouble(row[5], path, line));
        bars.push_back(bar);
    }
    return bars;
}

std::vector<NewsItem> LiveResearchSource::news(const std::string& symbol) {
    std::vector<csv::Row> rows = fetch("news", symbol, {"date", "title", "publisher", "link"});
    std::vector<NewsItem> items;
    for (const csv::Row& row : rows) {
        items.push_back(NewsItem{row[0], row[1], row[2], row[3]});
    }
    return items;
}

// ---- Phase 7 ----------------------------------------------------------------

std::vector<FinancialYear> LiveResearchSource::financials(const std::string& /*symbol*/) {
    throw std::runtime_error("FA is not built yet (phase 7)");
}

AnalystSummary LiveResearchSource::analysts(const std::string& /*symbol*/) {
    throw std::runtime_error("ANR is not built yet (phase 7)");
}

std::vector<Quote> LiveResearchSource::indices() {
    throw std::runtime_error("MKT is not built yet (phase 7)");
}

std::vector<Quote> LiveResearchSource::mostActive() {
    throw std::runtime_error("MKT is not built yet (phase 7)");
}
