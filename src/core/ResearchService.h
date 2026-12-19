// Owner: Adib Rouf
// Answers the function screens' questions and caches the answers, so moving
// between screens does not fetch the same thing twice. Strategy pattern: the
// actual loading is delegated to an IResearchSource.
#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "core/IResearchSource.h"

class ResearchService {
public:
    explicit ResearchService(std::unique_ptr<IResearchSource> source);

    // Each getter loads on first use and then returns the cached copy. The
    // references stay valid until clear(): std::map never moves its elements.
    // They throw what the source throws (std::runtime_error) and cache nothing then,
    // so the next call tries again.
    const CompanyProfile& profile(const std::string& symbol);
    const std::vector<PriceBar>& priceBars(const std::string& symbol);
    const std::vector<NewsItem>& news(const std::string& symbol);
    const std::vector<FinancialYear>& financials(const std::string& symbol);
    const AnalystSummary& analysts(const std::string& symbol);
    const std::vector<Quote>& indices();
    const std::vector<Quote>& mostActive();

    // Forgets everything, so the next request fetches fresh data (refresh).
    void clear();

private:
    // unique_ptr: the service is the only owner of its source (Strategy).
    std::unique_ptr<IResearchSource> source_;
    // Caches keyed by symbol.
    std::map<std::string, CompanyProfile> profiles_;
    std::map<std::string, std::vector<PriceBar>> bars_;
    std::map<std::string, std::vector<NewsItem>> news_;
    std::map<std::string, std::vector<FinancialYear>> financials_;
    std::map<std::string, AnalystSummary> analysts_;
    std::map<std::string, std::vector<Quote>> lists_;  // "indices" and "mostActive"
};
