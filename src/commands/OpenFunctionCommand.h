// Owner: Aman Kazi
// Command pattern: "des AAPL", "hp AAPL", "mkt", ... open a function screen.
// Undo puts back whatever was on the right side before.
#pragma once

#include <string>

#include "commands/ICommand.h"
#include "ui/Workspace.h"

class OpenFunctionCommand : public ICommand {
public:
    // code: "DES", "HP", ... symbol: "" for screens without one (MKT).
    OpenFunctionCommand(Workspace& workspace, std::string code, std::string symbol);

    // Loads the screen's data; a failed fetch throws and nothing changes.
    void execute() override;
    void undo() override;
    std::string name() const override;

private:
    // Reference: the workspace is owned by TerminalApp and outlives every command.
    Workspace& workspace_;
    std::string code_;
    std::string symbol_;
    Workspace::View previous_;  // the right side before execute(), restored by undo()
};
