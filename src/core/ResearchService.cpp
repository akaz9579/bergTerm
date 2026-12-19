// Owner: Adib Rouf
#include "core/ResearchService.h"

#include <utility>

namespace {

// One template for every cache: look the key up, and only on a miss call load()
// and store its result. Template because the seven caches hold different types.
template <typename Value, typename Loader>
const Value& cached(std::map<std::string, Value>& cache, const std::string& key, Loader load) {
    auto found = cache.find(key);
    if (found != cache.end()) {
        return found->second;
    }
    // load() runs before emplace, so if it throws nothing is stored and the next call retries.
    auto inserted = cache.emplace(key, load());
    return inserted.first->second;
}

}  // namespace

ResearchService::ResearchService(std::unique_ptr<IResearchSource> source)
    // Move: unique_ptr cannot be copied, so ownership passes from the parameter to source_.
    : source_(std::move(source)) {}

// Each lambda captures this and the symbol by reference: it runs inside cached(), before they go away.
const CompanyProfile& ResearchService::profile(const std::string& symbol) {
    return cached(profiles_, symbol, [&] { return source_->profile(symbol); });
}

const std::vector<PriceBar>& ResearchService::priceBars(const std::string& symbol) {
    return cached(bars_, symbol, [&] { return source_->priceBars(symbol); });
}

const std::vector<NewsItem>& ResearchService::news(const std::string& symbol) {
    return cached(news_, symbol, [&] { return source_->news(symbol); });
}

const std::vector<FinancialYear>& ResearchService::financials(const std::string& symbol) {
    return cached(financials_, symbol, [&] { return source_->financials(symbol); });
}

const AnalystSummary& ResearchService::analysts(const std::string& symbol) {
    return cached(analysts_, symbol, [&] { return source_->analysts(symbol); });
}

const std::vector<Quote>& ResearchService::indices() {
    return cached(lists_, "indices", [&] { return source_->indices(); });
}

const std::vector<Quote>& ResearchService::mostActive() {
    return cached(lists_, "mostActive", [&] { return source_->mostActive(); });
}

void ResearchService::clear() {
    profiles_.clear();
    bars_.clear();
    news_.clear();
    financials_.clear();
    analysts_.clear();
    lists_.clear();
}
