// Owner: Aman Kazi
#include "commands/OpenSymbolCommand.h"

#include <utility>

#include "ui/Workspace.h"

OpenSymbolCommand::OpenSymbolCommand(Workspace& workspace, std::string symbol)
    // By value then moved: the object keeps its own copy of the string, with no extra copy.
    : workspace_(workspace), symbol_(std::move(symbol)) {}

void OpenSymbolCommand::execute() {
    previous_ = workspace_.currentView();
    workspace_.closeFunction();
    workspace_.selectSymbol(symbol_);
}

void OpenSymbolCommand::undo() {
    workspace_.restoreView(previous_);
}

std::string OpenSymbolCommand::name() const {
    return "open " + symbol_;
}
