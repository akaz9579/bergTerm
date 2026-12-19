// Owner: Aman Kazi
// Command pattern: "watch remove <LIST> <SYM>". Undo puts the symbol back where it was.
// Seam: calls WatchlistManager (Raby).
#pragma once

#include <cstddef>
#include <string>

#include "commands/ICommand.h"

class WatchlistManager;

class RemoveFromWatchlistCommand : public ICommand {
public:
    RemoveFromWatchlistCommand(WatchlistManager& watchlists, std::string list, std::string symbol);

    void execute() override;
    void undo() override;
    std::string name() const override;

private:
    // Reference: the watchlist manager is owned by TerminalApp and outlives every command.
    WatchlistManager& watchlists_;
    std::string list_;
    std::string symbol_;
    std::size_t index_ = 0;  // where the symbol was, so undo() can put it back there
};
