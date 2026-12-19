// Owner: Aman Kazi
// Design pattern: Command (with undo).
// Every palette action that changes state is an object that knows how to do
// itself and how to reverse itself. CommandRegistry keeps the executed ones for undo.
#pragma once

#include <string>

class ICommand {
public:
    virtual ~ICommand() = default;
    virtual void execute() = 0;  // may throw; a command that throws is not added to history
    virtual void undo() = 0;
    virtual std::string name() const = 0;  // shown in the status line, e.g. "buy AAPL 10"
};
