# Owner: Aman Kazi (build and integration)
cmake_minimum_required(VERSION 3.16)
project(TerminalLite LANGUAGES CXX)

# FTXUI v6 requires C++17. The lecture examples used -std=c++14, so this is one
# step newer than class; nothing here uses C++17 beyond what FTXUI needs.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug)
endif()

# ---- FTXUI, pinned to a release tag --------------------------------------
include(FetchContent)
FetchContent_Declare(ftxui
  GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
  GIT_TAG        v6.1.9
  GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(ftxui)

# Warnings count as defects. Applied to our targets only, not to FTXUI.
set(TL_WARNINGS -Wall -Wextra)

# ---- core: domain models and services (no FTXUI) -------------------------
# core does not link FTXUI, so an FTXUI include under src/core/ fails to build.
add_library(core STATIC
  src/core/Quote.cpp
  src/core/PriceHistory.cpp
  src/core/MarketDataService.cpp
  src/core/WatchlistManager.cpp
  src/core/PortfolioManager.cpp
  src/core/ResearchService.cpp
)
target_include_directories(core PUBLIC src)
target_compile_options(core PRIVATE ${TL_WARNINGS})

# ---- storage: CSV files, data source, repository (no FTXUI) --------------
add_library(storage STATIC
  src/storage/Csv.cpp
  src/storage/CsvDataSource.cpp
  src/storage/StorageRepository.cpp
  src/storage/Process.cpp
  src/storage/LiveDataSource.cpp
  src/storage/FallbackDataSource.cpp
  src/storage/LiveResearchSource.cpp
  src/storage/OfflineResearchSource.cpp
)
target_link_libraries(storage PUBLIC core)
target_compile_options(storage PRIVATE ${TL_WARNINGS})

# ---- the app ---------------------------------------------------------------
add_executable(terminal_lite
  src/main.cpp
  src/commands/BuyCommand.cpp
  src/commands/SellCommand.cpp
  src/commands/AddToWatchlistCommand.cpp
  src/commands/RemoveFromWatchlistCommand.cpp
  src/commands/OpenSymbolCommand.cpp
  src/commands/PinSymbolCommand.cpp
  src/commands/OpenFunctionCommand.cpp
  src/commands/CommandRegistry.cpp
  src/ui/TerminalApp.cpp
  src/ui/Workspace.cpp
  src/ui/CommandPalette.cpp
  src/ui/Format.cpp
  src/ui/AsciiChart.cpp
  src/ui/panels/QuotePanel.cpp
  src/ui/panels/ChartPanel.cpp
  src/ui/panels/WatchlistPanel.cpp
  src/ui/panels/PortfolioPanel.cpp
  # Phase 6 function screens
  src/ui/functions/DescriptionPanel.cpp
  src/ui/functions/HistoryPanel.cpp
  src/ui/functions/NewsPanel.cpp

  # Phase 7 function screens
  src/ui/functions/FinancialsPanel.cpp
  src/ui/functions/AnalystPanel.cpp
  src/ui/functions/MarketPanel.cpp
)
# component pulls in dom and screen; naming all three makes the linker warn about duplicates.
target_link_libraries(terminal_lite PRIVATE storage ftxui::component)
target_compile_options(terminal_lite PRIVATE ${TL_WARNINGS})
# Lets the app find data/, user/, cache/ and tools/ no matter which folder it is started from.
target_compile_definitions(terminal_lite PRIVATE TERMINAL_LITE_ROOT="${CMAKE_SOURCE_DIR}")

# ---- tests: core + storage + AsciiChart, no FTXUI --------------------------
# AsciiChart lives under src/ui/ but is a pure function with no FTXUI include,
# so it is compiled straight into the tests.
add_executable(tests
  tests/test_main.cpp
  tests/test_csv.cpp
  tests/test_portfolio.cpp
  tests/test_chart.cpp
  tests/test_live.cpp
  tests/test_research.cpp

  tests/test_research6.cpp
  src/ui/Format.cpp

  tests/test_research7.cpp

  src/ui/AsciiChart.cpp
)
target_link_libraries(tests PRIVATE storage)
target_compile_options(tests PRIVATE ${TL_WARNINGS})
target_compile_definitions(tests PRIVATE TERMINAL_LITE_ROOT="${CMAKE_SOURCE_DIR}")

enable_testing()
add_test(NAME tests COMMAND tests)
