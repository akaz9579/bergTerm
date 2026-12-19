// Owner: Aman Kazi
// Command pattern: "watch add <LIST> <SYM>". Creates the list if it does not exist.
// Undo removes the list if this command created it, otherwise just the symbol.
// Seam: calls WatchlistManager (Raby).
#pragma once

#include <string>

#include "commands/ICommand.h"

class WatchlistManager;

class AddToWatchlistCommand : public ICommand {
public:
    AddToWatchlistCommand(WatchlistManager& watchlists, std::string list, std::string symbol);

    void execute() override;
    void undo() override;
    std::string name() const override;

private:
    // Reference: the watchlist manager is owned by TerminalApp and outlives every command.
    WatchlistManager& watchlists_;
    std::string list_;
    std::string symbol_;
    bool createdList_ = false;  // execute() made a new list, so undo() removes the whole list
};
