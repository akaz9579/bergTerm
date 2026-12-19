// Owner: Adib Rouf
#include "storage/OfflineResearchSource.h"

#include <stdexcept>

namespace {

[[noreturn]] void needsLive(const std::string& code) {
    throw std::runtime_error(code + " needs live data. Start the app without --offline.");
}

}  // namespace

CompanyProfile OfflineResearchSource::profile(const std::string&) { needsLive("DES"); }
std::vector<PriceBar> OfflineResearchSource::priceBars(const std::string&) { needsLive("HP"); }
std::vector<NewsItem> OfflineResearchSource::news(const std::string&) { needsLive("CN"); }
std::vector<FinancialYear> OfflineResearchSource::financials(const std::string&) { needsLive("FA"); }
AnalystSummary OfflineResearchSource::analysts(const std::string&) { needsLive("ANR"); }
std::vector<Quote> OfflineResearchSource::indices() { needsLive("MKT"); }
std::vector<Quote> OfflineResearchSource::mostActive() { needsLive("MKT"); }
