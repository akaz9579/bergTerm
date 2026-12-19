// Owner: Aman Kazi
#include "commands/RemoveFromWatchlistCommand.h"

#include <algorithm>
#include <utility>
#include <vector>

#include "core/WatchlistManager.h"

RemoveFromWatchlistCommand::RemoveFromWatchlistCommand(WatchlistManager& watchlists,
                                                       std::string list, std::string symbol)
    // By value then moved: the object keeps its own copy of the string, with no extra copy.
    : watchlists_(watchlists), list_(std::move(list)), symbol_(std::move(symbol)) {}

void RemoveFromWatchlistCommand::execute() {
    // symbols() throws for an unknown list; removeSymbol() throws if the symbol is not there.
    // Const reference: just reading the list, no copy needed; it stays valid until we change the list.
    const std::vector<std::string>& current = watchlists_.symbols(list_);
    auto it = std::find(current.begin(), current.end(), symbol_);
    index_ = static_cast<std::size_t>(it - current.begin());
    watchlists_.removeSymbol(list_, symbol_);
}

void RemoveFromWatchlistCommand::undo() {
    watchlists_.addSymbol(list_, symbol_);
    watchlists_.moveSymbol(list_, symbol_, index_);
}

std::string RemoveFromWatchlistCommand::name() const {
    return "watch remove " + list_ + " " + symbol_;
}
