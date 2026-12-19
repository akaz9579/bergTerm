// Owner: Aman Kazi
// Command pattern: "quote <SYM>", "chart <SYM>" and "gp <SYM>" show a symbol's
// quote and chart (closing any function screen). Undo puts back what was shown before.
#pragma once

#include <string>

#include "commands/ICommand.h"
#include "ui/Workspace.h"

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
    Workspace::View previous_;  // what was shown before execute(), restored by undo()
};
