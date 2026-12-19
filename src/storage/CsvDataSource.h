// Owner: Adib Rouf
// Strategy pattern: the offline data source. Reads the bundled sample files
// data/quotes.csv and data/history/<SYMBOL>.csv. Used with --offline, and as the
// backup when live data cannot be fetched.
#pragma once

#include <string>
#include <vector>

#include "core/IDataSource.h"

class CsvDataSource : public IDataSource {
public:
    explicit CsvDataSource(std::string dataDir);

    std::vector<Quote> loadQuotes() override;
    PriceHistory loadHistory(const std::string& symbol) override;
    // The sample prices never change, so this just picks the requested symbols out of quotes.csv.
    std::vector<Quote> fetchQuotes(const std::vector<std::string>& symbols) override;
    // Matches the start of a symbol or any part of a name, ignoring case.
    std::vector<SearchResult> search(const std::string& query) override;
    std::string label() const override;

private:
    std::string dataDir_;
};
