// Owner: Adib Rouf
// Design pattern: Strategy.
// MarketDataService talks to market data only through this interface, so the
// bundled sample files (CsvDataSource) and live Yahoo Finance data
// (LiveDataSource) are interchangeable, and the service never changes.
#pragma once

#include <string>
#include <vector>

#include "core/PriceHistory.h"
#include "core/Quote.h"
#include "core/SearchResult.h"

class IDataSource {
public:
    virtual ~IDataSource() = default;

    // The quotes the app starts with.
    // Throws std::runtime_error (with file name and line, or the fetch error) on failure.
    virtual std::vector<Quote> loadQuotes() = 0;
    virtual PriceHistory loadHistory(const std::string& symbol) = 0;

    // Fresh quotes for these symbols. Symbols the source does not know are left out.
    // Throws std::runtime_error if the source cannot be read at all.
    virtual std::vector<Quote> fetchQuotes(const std::vector<std::string>& symbols) = 0;

    // Securities whose symbol or name matches the query, best match first.
    virtual std::vector<SearchResult> search(const std::string& query) = 0;

    // One line for the status bar, so the user always knows whether prices are live.
    virtual std::string label() const = 0;
};
