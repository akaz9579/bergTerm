// Owner: Adib Rouf
#include "core/MarketDataService.h"

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <utility>

namespace {

std::string toUpper(std::string text) {
    for (char& c : text) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return text;
}

}  // namespace

MarketDataService::MarketDataService(std::unique_ptr<IDataSource> source)
    // Move: unique_ptr cannot be copied, so ownership passes from the parameter to source_.
    : source_(std::move(source)) {}

void MarketDataService::load() {
    quotes_ = source_->loadQuotes();
    histories_.clear();
}

const Quote* MarketDataService::find(const std::string& symbol) const {
    // Lambda as a predicate: compares each quote's symbol with the one we want.
    auto it = std::find_if(quotes_.begin(), quotes_.end(),
                           [&symbol](const Quote& q) { return q.symbol == symbol; });
    return it == quotes_.end() ? nullptr : &*it;
}

std::vector<Quote> MarketDataService::search(const std::string& prefix) const {
    const std::string wanted = toUpper(prefix);
    std::vector<Quote> matches;
    for (const Quote& q : quotes_) {
        if (toUpper(q.symbol).compare(0, wanted.size(), wanted) == 0) {
            matches.push_back(q);
        }
    }
    return matches;
}

const PriceHistory& MarketDataService::history(const std::string& symbol) {
    if (find(symbol) == nullptr) {
        throw std::out_of_range("unknown symbol " + symbol);
    }
    auto cached = histories_.find(symbol);
    if (cached != histories_.end()) {
        return cached->second;
    }
    // emplace, because PriceHistory has no default constructor for histories_[symbol].
    auto inserted = histories_.emplace(symbol, source_->loadHistory(symbol));
    return inserted.first->second;
}
