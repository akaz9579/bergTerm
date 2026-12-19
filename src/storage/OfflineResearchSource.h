// Owner: Adib Rouf
// Strategy pattern: the research source for --offline. The sample data has no
// company profiles, news or financials, and making them up would be worse than
// saying so, so every function screen explains that it needs live data.
#pragma once

#include <string>
#include <vector>

#include "core/IResearchSource.h"

class OfflineResearchSource : public IResearchSource {
public:
    CompanyProfile profile(const std::string& symbol) override;
    std::vector<PriceBar> priceBars(const std::string& symbol) override;
    std::vector<NewsItem> news(const std::string& symbol) override;
    std::vector<FinancialYear> financials(const std::string& symbol) override;
    AnalystSummary analysts(const std::string& symbol) override;
    std::vector<Quote> indices() override;
    std::vector<Quote> mostActive() override;
};
