// Owner: Raby Meelar
#include "core/WatchlistManager.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <stdexcept>

std::vector<std::string>& WatchlistManager::listFor(const std::string& name) {
    auto it = lists_.find(name);
    if (it == lists_.end()) {
        throw std::out_of_range("no watchlist named " + name);
    }
    return it->second;
}

const std::vector<std::string>& WatchlistManager::listFor(const std::string& name) const {
    auto it = lists_.find(name);
    if (it == lists_.end()) {
        throw std::out_of_range("no watchlist named " + name);
    }
    return it->second;
}

void WatchlistManager::createList(const std::string& name) {
    if (name.empty()) {
        throw std::invalid_argument("watchlist name cannot be empty");
    }
    if (hasList(name)) {
        throw std::invalid_argument("watchlist " + name + " already exists");
    }
    lists_[name] = {};
}

void WatchlistManager::removeList(const std::string& name) {
    listFor(name);  // throws for an unknown list
    lists_.erase(name);
}

bool WatchlistManager::hasList(const std::string& name) const {
    return lists_.count(name) > 0;
}

void WatchlistManager::addSymbol(const std::string& list, const std::string& symbol) {
    std::vector<std::string>& symbols = listFor(list);
    if (std::find(symbols.begin(), symbols.end(), symbol) != symbols.end()) {
        throw std::invalid_argument(symbol + " is already in " + list);
    }
    symbols.push_back(symbol);
}

void WatchlistManager::removeSymbol(const std::string& list, const std::string& symbol) {
    std::vector<std::string>& symbols = listFor(list);
    auto it = std::find(symbols.begin(), symbols.end(), symbol);
    if (it == symbols.end()) {
        throw std::invalid_argument(symbol + " is not in " + list);
    }
    symbols.erase(it);
}

void WatchlistManager::pinSymbol(const std::string& list, const std::string& symbol) {
    moveSymbol(list, symbol, 0);
}

void WatchlistManager::moveSymbol(const std::string& list, const std::string& symbol, std::size_t index) {
    std::vector<std::string>& symbols = listFor(list);
    auto it = std::find(symbols.begin(), symbols.end(), symbol);
    if (it == symbols.end()) {
        throw std::invalid_argument(symbol + " is not in " + list);
    }
    symbols.erase(it);
    index = std::min(index, symbols.size());
    symbols.insert(symbols.begin() + static_cast<std::ptrdiff_t>(index), symbol);
}

std::vector<std::string> WatchlistManager::listNames() const {
    std::vector<std::string> names;
    for (const auto& pair : lists_) {  // std::map keeps its keys sorted
        names.push_back(pair.first);
    }
    return names;
}

const std::vector<std::string>& WatchlistManager::symbols(const std::string& list) const {
    return listFor(list);
}
