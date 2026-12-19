// Owner: Adib Rouf
// Design pattern: Strategy, like IDataSource.
// The function screens get their data only through this interface, so the live
// Yahoo Finance source and the offline stand-in are interchangeable, and tests
// can use a fake. Kept separate from IDataSource (interface segregation): a
// source of prices does not have to know about news or financials.
#pragma once

#include <string>
#include <vector>

#include "core/Quote.h"
#include "core/Research.h"

class IResearchSource {
public:
    virtual ~IResearchSource() = default;

    // Every method throws std::runtime_error with a short reason when the data
    // cannot be had (no internet, unknown symbol, offline mode).

    // Phase 6
    virtual CompanyProfile profile(const std::string& symbol) = 0;    // DES
    virtual std::vector<PriceBar> priceBars(const std::string& symbol) = 0;  // HP, newest first
    virtual std::vector<NewsItem> news(const std::string& symbol) = 0;       // CN, newest first

    // Phase 7
    virtual std::vector<FinancialYear> financials(const std::string& symbol) = 0;  // FA, newest first
    virtual AnalystSummary analysts(const std::string& symbol) = 0;                // ANR
    virtual std::vector<Quote> indices() = 0;     // MKT: major market indices
    virtual std::vector<Quote> mostActive() = 0;  // MKT: most traded stocks today
};
