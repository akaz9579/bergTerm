<!-- Owner: shared (all three) -->
# The big picture (all three should know this)

The instructor can ask any of us about any module, so each person should be able to give this two-minute overview and then go deep on their own files. Each person's script is in this folder: `AMAN.md`, `ADIB.md`, `RABY.md`.

## Say this first

Terminal Lite is a C++17 terminal app built with FTXUI. It shows quotes, a price chart, watchlists and a simulated portfolio, and you drive it from a command palette. The data is fictional and lives in CSV files.

The code has three layers that only call downward:

1. `src/ui/` and `src/commands/` are the screen and the palette (Aman).
2. `src/core/` holds the domain classes: market data, watchlists, the portfolio (Adib and Raby).
3. `src/storage/` reads and writes CSV files (Adib and Raby).

`core` never includes FTXUI. That rule is enforced by CMake: the `core` library does not link FTXUI, so an FTXUI include there would not compile. That also lets the tests build without FTXUI.

## The design patterns, one line each

- Strategy: `MarketDataService` gets data through the `IDataSource` interface. `CsvDataSource` (sample files) and `LiveDataSource` (Yahoo Finance through a Python script) are two strategies, and the service does not know which one it has.
- Strategy again for the function screens: `IResearchSource`, with `LiveResearchSource` and `OfflineResearchSource`, cached by `ResearchService`. The screens are `FunctionPanel`s that `Workspace` shows through the base class.
- Decorator: `FallbackDataSource` is also an `IDataSource`. It wraps the live and sample sources and switches to the sample one if live data cannot load at startup.
- Command: every palette action that changes state is an `ICommand` object with `execute()` and `undo()`. `CommandRegistry` keeps executed commands so `u` can undo them newest first.
- Observer: `PortfolioManager` notifies its `IObserver`s after every change. `PortfolioPanel` is one, so a buy shows up on screen immediately.
- Repository: `StorageRepository` is the only class that knows the file formats. The domain classes never touch files.

## The ownership chain

Know this cold, because ownership questions are the most likely.

1. `main.cpp` creates a `CsvDataSource` with `std::make_unique`. For live data it also creates a `LiveDataSource` and moves both into a `FallbackDataSource`, which owns them through two `unique_ptr`s. Whichever is the result moves into `TerminalApp`.
2. `TerminalApp` moves it into `MarketDataService`, which owns it through a `std::unique_ptr<IDataSource>`. One owner, so `unique_ptr`.
3. `TerminalApp` owns every service, the workspace, the palette and the registry as plain members (by value).
4. Members are built in the order they are declared and destroyed in reverse. The services are declared before `workspace_`, so they exist before the panels that reference them and outlive them.
5. `Workspace` owns the four panels by value. Panels hold references to the services.
6. `CommandRegistry` owns executed commands in `std::vector<std::unique_ptr<ICommand>>`.
7. `PortfolioManager` holds raw `IObserver*` pointers that do not own anything. `PortfolioPanel` removes itself in its destructor.
8. Nothing uses `shared_ptr`, because nothing has more than one owner.

Every ownership choice in the code has a one-line comment above it saying why. If you are asked about one, read the comment and expand on it.

## Where our three areas meet

These are the "seams" from the handoff. Be ready to explain both sides of yours.

- `BuyCommand` and `SellCommand` (Aman) call `PortfolioManager::buy` and `sell` (Raby), using the price from `MarketDataService::find` (Adib).
- The panels (Aman) read `MarketDataService` (Adib) and `WatchlistManager` and `PortfolioManager` (Raby).
- `PortfolioManager::totalValue` (Raby) takes a `MarketDataService` (Adib) to price each position.
- `ChartPanel` (Aman) draws the lines that `renderAsciiChart` (Adib) returns.
- `StorageRepository` (Raby) uses `csv::readFile` and `csv::writeFile` (Adib).

## Running it during the interview

```bash
cmake --build build && ./build/tests
```

```bash
rm -rf user && ./build/terminal_lite --offline
```

Leave out `--offline` for live prices (it needs the `.venv` with `yfinance`; see the README).

`docs/DEMO.md` has the full demo, with the exact numbers that appear on screen.

## Cross-review pairs

Each of us should also be able to explain one module we did not write. The suggested pairs follow the seams:

- Aman reviews Raby's `PortfolioManager` (his commands call it).
- Adib reviews Aman's `ChartPanel` and `CommandRegistry` (the chart draws his output).
- Raby reviews Adib's `Csv` (her repository depends on it).

Read the other person's script for that module and walk through the code together once.
