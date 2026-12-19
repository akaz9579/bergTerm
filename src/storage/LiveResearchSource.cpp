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
