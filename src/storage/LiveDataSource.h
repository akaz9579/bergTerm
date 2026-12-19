// Owner: Adib Rouf
// Strategy pattern: the live data source. Runs tools/fetch.py (Python and
// yfinance), which downloads from Yahoo Finance and writes tab-separated files
// into the cache folder, then reads those files with the same csv code as the
// sample data. The C++ never talks to the network itself.
#pragma once

#include <string>
#include <vector>

#include "core/IDataSource.h"

class LiveDataSource : public IDataSource {
public:
    // python: the interpreter to run (for example .venv/bin/python3).
    // script: path to tools/fetch.py. cacheDir: where the script writes its files.
    // startSymbols: what loadQuotes() fetches when the app starts.
    LiveDataSource(std::string python, std::string script, std::string cacheDir,
                   std::vector<std::string> startSymbols);

    std::vector<Quote> loadQuotes() override;
    // Reads the history saved by the last fetch of this symbol; fetches it first if there is none.
    PriceHistory loadHistory(const std::string& symbol) override;
    // Invalid symbols are left out; throws invalid_argument only if none is valid.
    std::vector<Quote> fetchQuotes(const std::vector<std::string>& symbols) override;
    std::vector<SearchResult> search(const std::string& query) override;
    std::string label() const override;

    // Input checks. Symbols and queries end up as arguments to another program,
    // so anything outside these characters is refused before it gets there.
    // Symbol: 1 to 15 of A-Z a-z 0-9 . - ^ =   (BRK-B, ^GSPC, EURUSD=X, SHOP.TO)
    static bool isValidSymbol(const std::string& symbol);
    // Query: 1 to 40 of letters, digits, spaces, . - &
    static bool isValidQuery(const std::string& query);

private:
    // Runs the script with these arguments; throws std::runtime_error with its error line on failure.
    void runScript(const std::vector<std::string>& args) const;

    std::string python_;
    std::string script_;
    std::string cacheDir_;
    std::vector<std::string> startSymbols_;
};
