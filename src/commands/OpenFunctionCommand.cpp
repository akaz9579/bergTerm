// Owner: Aman Kazi
#include "commands/OpenFunctionCommand.h"

#include <utility>

// By value then moved: the object keeps its own copies of the strings, with no extra copy.
OpenFunctionCommand::OpenFunctionCommand(Workspace& workspace, std::string code, std::string symbol)
    : workspace_(workspace), code_(std::move(code)), symbol_(std::move(symbol)) {}

void OpenFunctionCommand::execute() {
    previous_ = workspace_.currentView();
    workspace_.showFunction(code_, symbol_);
}

void OpenFunctionCommand::undo() {
    workspace_.restoreView(previous_);
}

std::string OpenFunctionCommand::name() const {
    return symbol_.empty() ? code_ : code_ + " " + symbol_;
}
