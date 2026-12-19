// Owner: Aman Kazi
// Builds every object once and hands each its dependencies through constructors.
#include <memory>
#include <string>
#include <utility>

#include "storage/CsvDataSource.h"
#include "ui/TerminalApp.h"

int main() {
    // TERMINAL_LITE_ROOT is set by CMake to the project folder, so data/ and
    // user/ are found no matter where the app is started from.
    const std::string root = TERMINAL_LITE_ROOT;

    // unique_ptr: the app will be the only owner of the data source; std::move hands it over.
    std::unique_ptr<IDataSource> source = std::make_unique<CsvDataSource>(root + "/data");

    const double startingCash = 100000.0;
    TerminalApp app(std::move(source), root + "/user", startingCash);
    return app.run();
}
