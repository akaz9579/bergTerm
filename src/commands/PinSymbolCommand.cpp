// Owner: Aman Kazi
#include "commands/PinSymbolCommand.h"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>

#include "core/WatchlistManager.h"

PinSymbolCommand::PinSymbolCommand(WatchlistManager& watchlists, std::string list, std::string symbol)
    // By value then moved: the object keeps its own copy of the string, with no extra copy.
    : watchlists_(watchlists), list_(std::move(list)), symbol_(std::move(symbol)) {}

void PinSymbolCommand::execute() {
    // Const reference: just reading the list, no copy needed; it stays valid until we change the list.
    const std::vector<std::string>& current = watchlists_.symbols(list_);  // throws for an unknown list
    auto it = std::find(current.begin(), current.end(), symbol_);
    if (it == current.end()) {
        throw std::invalid_argument(symbol_ + " is not in " + list_);
    }
    previousIndex_ = static_cast<std::size_t>(it - current.begin());
    watchlists_.pinSymbol(list_, symbol_);
}

void PinSymbolCommand::undo() {
    watchlists_.moveSymbol(list_, symbol_, previousIndex_);
}

std::string PinSymbolCommand::name() const {
    return "watch pin " + list_ + " " + symbol_;
}
