// Owner: Adib Rouf
#include "storage/Process.h"

#include <cstdio>
#include <memory>
#include <stdexcept>
#include <sys/wait.h>

namespace process {

namespace {

// Custom deleter: a FILE* from popen must be closed with pclose, not fclose or delete.
struct PipeCloser {
    void operator()(FILE* pipe) const { pclose(pipe); }
};

}  // namespace

std::string shellQuote(const std::string& arg) {
    std::string quoted = "'";
    for (char c : arg) {
        if (c == '\'') {
            quoted += "'\\''";  // close the quote, add an escaped ', reopen the quote
        } else {
            quoted += c;
        }
    }
    return quoted + "'";
}

Result run(const std::vector<std::string>& args) {
    std::string command;
    for (const std::string& arg : args) {
        command += shellQuote(arg) + " ";
    }
    command += "2>&1";  // capture error messages too

    // unique_ptr with a custom deleter (RAII): if anything below throws, the pipe is still closed.
    std::unique_ptr<FILE, PipeCloser> pipe(popen(command.c_str(), "r"));
    if (!pipe) {
        throw std::runtime_error("could not start " + (args.empty() ? std::string("a program") : args[0]));
    }

    Result result;
    char buffer[4096];
    std::size_t count = 0;
    while ((count = std::fread(buffer, 1, sizeof buffer, pipe.get())) > 0) {
        result.output.append(buffer, count);
    }
    // release(): we close it ourselves here, because we need pclose's return value.
    int status = pclose(pipe.release());
    result.exitCode = (status != -1 && WIFEXITED(status)) ? WEXITSTATUS(status) : -1;
    return result;
}

std::string lastLine(const std::string& output) {
    std::size_t end = output.find_last_not_of("\r\n \t");
    if (end == std::string::npos) {
        return "";
    }
    std::size_t start = output.rfind('\n', end);
    start = (start == std::string::npos) ? 0 : start + 1;
    return output.substr(start, end - start + 1);
}

}  // namespace process
