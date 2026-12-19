// Owner: Aman Kazi
#include "commands/CommandRegistry.h"

#include <algorithm>
#include <stdexcept>
#include <cctype>
#include <exception>
#include <sstream>
#include <utility>

void CommandRegistry::add(const std::string& verb, const std::string& usage, Factory factory) {
    // By value then moved: the registry takes ownership of the factory lambda.
    entries_[verb] = Entry{usage, std::move(factory)};
}

std::vector<std::string> CommandRegistry::splitWords(const std::string& line) {
    std::istringstream stream(line);
    std::vector<std::string> words;
    std::string word;
    while (stream >> word) {  // >> skips any amount of whitespace
        words.push_back(word);
    }
    return words;
}

CommandRegistry::Result CommandRegistry::run(const std::string& line) {
    std::vector<std::string> words = splitWords(line);
    if (words.empty()) {
        return {"", true};
    }
    std::string verb = words[0];
    std::transform(verb.begin(), verb.end(), verb.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (verb == "undo") {
        return undo();
    }
    auto entry = entries_.find(verb);
    if (entry == entries_.end()) {
        return {"Unknown command '" + words[0] + "'. Press ? for the list of commands.", false};
    }

    std::vector<std::string> args(words.begin() + 1, words.end());
    // unique_ptr: the factory hands the new command to us; it moves into history_ on success.
    std::unique_ptr<ICommand> command;
    try {
        command = entry->second.factory(args);
    } catch (const std::invalid_argument& e) {
        // Bad words: show the problem and how the command is used.
        return {std::string(e.what()) + ". Usage: " + entry->second.usage, false};
    } catch (const std::exception& e) {
        // The words were fine but something else failed (a live fetch, for example):
        // the usage line would not help, so show the problem alone.
        return {e.what(), false};
    }
    try {
        command->execute();
    } catch (const std::exception& e) {
        // The command itself failed (not enough cash, unknown list, ...): nothing goes into history.
        return {e.what(), false};
    }
    std::string done = command->name();
    // Move: history_ becomes the only owner of the executed command.
    history_.push_back(std::move(command));
    return {done, true};
}

CommandRegistry::Result CommandRegistry::undo() {
    if (history_.empty()) {
        return {"Nothing to undo", false};
    }
    // Command pattern: the newest command knows how to reverse itself.
    // Undo first, pop after: if undo() throws, the command stays in history.
    // Non-owning reference: history_ still owns the command until pop_back().
    ICommand& last = *history_.back();
    try {
        last.undo();
    } catch (const std::exception& e) {
        return {std::string("Could not undo ") + last.name() + ": " + e.what(), false};
    }
    std::string message = "Undid " + last.name();
    history_.pop_back();  // destroys the command: history_ was its only owner
    return {message, true};
}

std::vector<std::string> CommandRegistry::usages() const {
    std::vector<std::string> lines;
    for (const auto& pair : entries_) {
        lines.push_back(pair.second.usage);
    }
    return lines;
}

bool CommandRegistry::has(const std::string& verb) const {
    std::string lower = verb;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return entries_.count(lower) > 0 || lower == "undo";
}
