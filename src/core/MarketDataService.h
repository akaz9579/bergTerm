// Owner: Adib Rouf
// Answers quote and history questions for the rest of the app.
// Uses the Strategy pattern: the actual loading is delegated to an IDataSource.
#pragma once

#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "core/IDataSource.h"
#include "core/PriceHistory.h"
#include "core/Quote.h"
#include "core/SearchResult.h"

class MarketDataService {
public:
    explicit MarketDataService(std::unique_ptr<IDataSource> source);

    // Loads quotes from the source. Separate from the constructor so the app can
    // catch a bad-file error and show it in the status bar instead of crashing.
    void load();

    // Raw pointer: non-owning view into quotes_. nullptr means "not loaded".
    // Use it straight away and never store it: refresh() and ensure() can add
    // quotes, and a vector that grows may move its elements.
    const Quote* find(const std::string& symbol) const;

    // Loaded quotes whose symbol starts with prefix ("" gives all of them).
    std::vector<Quote> search(const std::string& prefix) const;

    // Fetches fresh quotes for these symbols from the source and adds or replaces
    // them; their cached histories are dropped so the chart reloads. Returns how
    // many came back. Throws what the source throws (std::runtime_error).
    std::size_t refresh(const std::vector<std::string>& symbols);
    // refresh() for every loaded symbol.
    std::size_t refreshAll();
    // find(), but asks the source first if the symbol is not loaded yet.
    // nullptr if the source does not know it either.
    const Quote* ensure(const std::string& symbol);

    // Asks the source (not just the loaded quotes) for matching securities.
    std::vector<SearchResult> lookup(const std::string& query);
    // Where the prices come from, for the status bar.
    std::string sourceLabel() const;

    // Non-const because it loads and caches the history the first time it is asked for.
    // Throws std::out_of_range for an unknown symbol.
    const PriceHistory& history(const std::string& symbol);

private:
    // unique_ptr: the service is the only owner of its data source (Strategy).
    std::unique_ptr<IDataSource> source_;
    std::vector<Quote> quotes_;
    // Cache, filled on first request. PriceHistory has no default constructor,
    // so add entries with emplace(), not histories_[symbol] = ...
    std::map<std::string, PriceHistory> histories_;
};
