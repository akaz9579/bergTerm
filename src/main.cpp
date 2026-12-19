// Owner: Aman Kazi
// Builds every object once and hands each its dependencies through constructors.
//
//   ./build/terminal_lite            live prices, falling back to the sample data
//   ./build/terminal_lite --offline  sample data only, no network
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "storage/CsvDataSource.h"
#include "storage/FallbackDataSource.h"
#include "storage/LiveDataSource.h"
#include "storage/LiveResearchSource.h"
#include "storage/OfflineResearchSource.h"
#include "ui/TerminalApp.h"

int main(int argc, char* argv[]) {
    // TERMINAL_LITE_ROOT is set by CMake to the project folder, so data/, user/
    // and tools/ are found no matter where the app is started from.
    const std::string root = TERMINAL_LITE_ROOT;

    bool offline = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--offline") {
            offline = true;
        } else {
            std::cerr << "usage: terminal_lite [--offline]\n";
            return 2;
        }
    }

    // unique_ptr: the app will be the only owner of the data source; std::move hands it over.
    std::unique_ptr<IDataSource> source = std::make_unique<CsvDataSource>(root + "/data");
    // The function screens' data (DES, HP, ...). Offline, each screen says it needs live data.
    std::unique_ptr<IResearchSource> research = std::make_unique<OfflineResearchSource>();
    if (!offline) {
        // The project's own virtual environment if it exists (README explains how to make it).
        std::string python = root + "/.venv/bin/python3";
        if (!std::filesystem::exists(python)) {
            python = "python3";
        }
        // The same ten symbols the sample data has, so both modes start with the same list.
        std::vector<std::string> startSymbols = {"AAPL", "MSFT", "GOOGL", "AMZN", "NVDA",
                                                 "META", "TSLA", "JPM",   "V",    "KO"};
        auto live = std::make_unique<LiveDataSource>(python, root + "/tools/fetch.py", root + "/cache",
                                                     std::move(startSymbols));
        // Decorator: live first, the sample files (already in source) if live cannot load.
        source = std::make_unique<FallbackDataSource>(std::move(live), std::move(source));
        research = std::make_unique<LiveResearchSource>(python, root + "/tools/fetch.py", root + "/cache");
        std::cout << "Fetching live prices..." << std::endl;  // the first fetch takes a few seconds
    }

    const double startingCash = 100000.0;
    TerminalApp app(std::move(source), std::move(research), root + "/user", startingCash);
    return app.run();
}
