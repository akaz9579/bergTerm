// Owner: Aman Kazi
// Command pattern: "quote <SYM>" and "chart <SYM>" switch the selected symbol.
// Undo switches back to the symbol that was selected before.
#pragma once

#include <string>

#include "commands/ICommand.h"

class Workspace;

class OpenSymbolCommand : public ICommand {
public:
    OpenSymbolCommand(Workspace& workspace, std::string symbol);

    void execute() override;
    void undo() override;
    std::string name() const override;

private:
    // Reference: the workspace is owned by TerminalApp and outlives every command.
    Workspace& workspace_;
    std::string symbol_;
    std::string previous_;  // what was selected before execute(), restored by undo()
};
