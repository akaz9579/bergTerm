// Owner: Adib Rouf
// Strategy pattern: the live research source. Like LiveDataSource, it runs
// tools/fetch.py and reads the tab-separated files it writes, here under
// cache/research/<SYMBOL>/ (and cache/research/market/ for MKT).
#pragma once

#include <string>
#include <vector>

#include "core/IResearchSource.h"
#include "storage/Csv.h"

class LiveResearchSource : public IResearchSource {
public:
    // python: the interpreter. script: tools/fetch.py. cacheDir: the cache/ folder.
    LiveResearchSource(std::string python, std::string script, std::string cacheDir);

    // Phase 6
    CompanyProfile profile(const std::string& symbol) override;
    std::vector<PriceBar> priceBars(const std::string& symbol) override;
    std::vector<NewsItem> news(const std::string& symbol) override;

    // Phase 7
    std::vector<FinancialYear> financials(const std::string& symbol) override;
    AnalystSummary analysts(const std::string& symbol) override;
    std::vector<Quote> indices() override;
    std::vector<Quote> mostActive() override;

private:
    // Runs "fetch.py <kind> <cacheDir> <symbol>" and reads the file it writes:
    // cache/research/<SYMBOL>/<kind>.tsv, or cache/research/market/<kind>.tsv when
    // symbol is "". Checks the symbol first (LiveDataSource::isValidSymbol).
    // Returns the rows after the header; throws std::runtime_error on failure.
    std::vector<csv::Row> fetch(const std::string& kind, const std::string& symbol,
                                const csv::Row& header);
    // The path fetch() reads, so parsers can name it in error messages.
    std::string pathFor(const std::string& kind, const std::string& symbol) const;

    std::string python_;
    std::string script_;
    std::string cacheDir_;
};
