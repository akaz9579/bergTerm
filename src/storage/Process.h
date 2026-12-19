// Owner: Adib Rouf
// Runs another program (the Python fetch script) and captures what it prints.
// POSIX only (macOS, Linux, WSL), through popen.
#pragma once

#include <string>
#include <vector>

namespace process {

struct Result {
    int exitCode = -1;   // 0 means success
    std::string output;  // everything the program printed, stdout and stderr together
};

// Wraps one argument in single quotes so the shell passes it through unchanged:
// it's  ->  'it'\''s'. Nothing inside single quotes is special to the shell.
std::string shellQuote(const std::string& arg);

// Runs args[0] with the remaining arguments and waits for it to finish.
// Every argument is quoted with shellQuote, so user input cannot add shell commands.
// Throws std::runtime_error if the program cannot be started at all.
Result run(const std::vector<std::string>& args);

// The last non-empty line of the output: where the fetch script puts its error.
std::string lastLine(const std::string& output);

// Runs "python script args..." for tools/fetch.py. On a non-zero exit, throws
// std::runtime_error("live data: <the script's error line>").
void runScript(const std::string& python, const std::string& script, const std::vector<std::string>& args);

}  // namespace process
