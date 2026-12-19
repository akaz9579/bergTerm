// Owner: Aman Kazi
// Command pattern: "watch pin <LIST> <SYM>" moves a symbol to the top of its list.
// Undo moves it back to where it was. Seam: calls WatchlistManager (Raby).
#pragma once

#include <cstddef>
#include <string>

#include "commands/ICommand.h"

class WatchlistManager;

class PinSymbolCommand : public ICommand {
public:
    PinSymbolCommand(WatchlistManager& watchlists, std::string list, std::string symbol);

    void execute() override;
    void undo() override;
    std::string name() const override;

private:
    // Reference: the watchlist manager is owned by TerminalApp and outlives every command.
    WatchlistManager& watchlists_;
    std::string list_;
    std::string symbol_;
    std::size_t previousIndex_ = 0;  // where the symbol was before pinning
};
