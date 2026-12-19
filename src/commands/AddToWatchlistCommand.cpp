// Owner: Aman Kazi
#include "commands/AddToWatchlistCommand.h"

#include <utility>

#include "core/WatchlistManager.h"

AddToWatchlistCommand::AddToWatchlistCommand(WatchlistManager& watchlists, std::string list,
                                             std::string symbol)
    // By value then moved: the object keeps its own copy of the string, with no extra copy.
    : watchlists_(watchlists), list_(std::move(list)), symbol_(std::move(symbol)) {}

void AddToWatchlistCommand::execute() {
    createdList_ = !watchlists_.hasList(list_);
    if (createdList_) {
        watchlists_.createList(list_);
    }
    // Throws if the symbol is already there. That can only happen for an existing
    // list, so a failed command never leaves behind a list it created.
    watchlists_.addSymbol(list_, symbol_);
}

void AddToWatchlistCommand::undo() {
    if (createdList_) {
        watchlists_.removeList(list_);
    } else {
        watchlists_.removeSymbol(list_, symbol_);
    }
}

std::string AddToWatchlistCommand::name() const {
    return "watch add " + list_ + " " + symbol_;
}
