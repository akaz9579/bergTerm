// Owner: Aman Kazi
// Turns a palette line into a command, runs it, and keeps the undo history.
// Each verb ("buy", "watch", ...) maps to a factory lambda that builds the
// command from the remaining words. TerminalApp registers the factories, so the
// registry itself does not depend on any service.
#pragma once

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "commands/ICommand.h"

class CommandRegistry {
public:
    // A factory gets the words after the verb and returns a new command.
    // It throws std::invalid_argument when the words are wrong.
    using Factory = std::function<std::unique_ptr<ICommand>(const std::vector<std::string>& args)>;

    // What happened, for the status line.
    struct Result {
        std::string message;
        bool ok = true;
    };

    // factory by value: the registry keeps it, so callers can pass a temporary lambda.
    void add(const std::string& verb, const std::string& usage, Factory factory);

    // Parses and runs one palette line ("undo" is handled here).
    // Never throws: every error comes back as a Result with ok == false.
    Result run(const std::string& line);

    // True if verb is registered (case-insensitive).
    bool has(const std::string& verb) const;

    // Undoes the most recent command.
    Result undo();

    // One usage line per registered verb, for the help screen.
    std::vector<std::string> usages() const;

    // Splits a line on spaces: "buy  AAPL 3" gives {"buy", "AAPL", "3"}.
    static std::vector<std::string> splitWords(const std::string& line);

private:
    struct Entry {
        std::string usage;
        Factory factory;
    };
    std::map<std::string, Entry> entries_;
    // unique_ptr: the registry is the only owner of executed commands.
    std::vector<std::unique_ptr<ICommand>> history_;
};
