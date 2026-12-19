<!-- Owner: Raby Meelar (docs) -->
# Terminal Lite

Terminal Lite is a keyboard-driven market data workspace that runs in a terminal. It shows quotes, an ASCII price chart, watchlists and a simulated portfolio, and you drive it with a command palette. It is written in C++17 with the FTXUI library.

By default it shows live prices from Yahoo Finance, fetched by a small Python script that uses the `yfinance` package. You can open and search any ticker Yahoo knows. If live data cannot be loaded at startup (no internet, no Python, or Yahoo refusing requests), the app falls back to the bundled sample data and says why. Run it with `--offline` to use only the sample data. The sample prices are fictional: the ten tickers are real symbols, but every price came from a seeded random walk.

Trades are always simulated, against a starting balance of 100,000.00. The status line always says which data you are looking at.

This is the CSE 3150 (C++ Essentials) course project of Aman Kazi, Adib Rouf and Raby Meelar at UConn.

## Building

You need a C++17 compiler, CMake 3.16 or newer, Git, and an internet connection the first time you configure, because CMake downloads FTXUI v6.1.9.

On macOS, Apple clang comes with the Xcode command line tools, and CMake comes from Homebrew:

```bash
brew install cmake
```

On Windows, use WSL 2 with Ubuntu:

```bash
sudo apt install build-essential cmake git
```

For live data you also need Python 3. Make a virtual environment in this folder and install `yfinance` into it (the app looks for `.venv/` first):

```bash
python3 -m venv .venv
```

```bash
.venv/bin/pip install -r tools/requirements.txt
```

That installs `yfinance` 1.9.0, the version the code was checked against; other versions return some fields in different units. Skip those two steps and the app still runs, on the sample data.

Then, from this folder:

```bash
cmake -S . -B build
```

```bash
cmake --build build
```

Run the app with live data:

```bash
./build/terminal_lite
```

Or with the sample data only:

```bash
./build/terminal_lite --offline
```

Starting with live data takes a few seconds while the first prices download.

Run the tests:

```bash
./build/tests
```

The tests print `All tests passed` and exit with 0, or list each failure and exit with 1. They need neither FTXUI nor the network: the live data tests run `tests/fake_fetch.sh`, a shell script that writes canned files in place of the Python script.

The app needs a terminal of at least 70 by 20 characters. In a smaller one it shows the size it needs and waits for you to resize or press `q`.

## Using it

The screen has four panels. On the left, the watchlist sits above the portfolio. On the right, the quote for the selected symbol sits above its chart. Below them are the status line and the key hints. The panel with focus has a coloured border.

### Keys

| Key | Action |
|---|---|
| `Tab` | Move focus to the next panel |
| Up, Down or `j`, `k` | Move the selection, when the watchlist has focus |
| Left, Right or `h`, `l` | Switch between all symbols and each watchlist, when the watchlist has focus |
| Enter | Open the symbol under the cursor, when the watchlist has focus |
| `r` | Refresh every loaded price |
| `/` | Open the command palette |
| `u` | Undo the last command |
| `?` | Show the help screen |
| `q` | Save and quit |

### Palette commands

Press `/`, type a command, and press Enter. Escape closes the palette. Symbols can be typed in any case.

| Command | What it does |
|---|---|
| `quote SYM` or `chart SYM` | Selects a symbol, so the quote and chart panels show it. With live data, any ticker works and is fetched the first time |
| `search NAME` | Finds tickers by company name or symbol and lists them in the watchlist panel. Enter opens one; `h` or `l` goes back |
| `refresh` | Same as `r` |
| `buy SYM QTY` | Buys at the current price, if you have the cash |
| `sell SYM QTY` | Sells at the current price, if you hold the shares |
| `watch add LIST SYM` | Adds a symbol to a watchlist, creating the list if needed |
| `watch remove LIST SYM` | Removes a symbol from a watchlist |
| `watch pin LIST SYM` | Moves a symbol to the top of its watchlist |
| `undo` | Same as `u` |
| `help` | Same as `?` |

List names may contain letters, digits, `-` and `_`. A mistyped command, an unknown symbol, a quantity that is not a positive whole number, or a trade you cannot afford shows a message in the status line and changes nothing.

`search` and `refresh` only change what is on screen, so they are not undoable and are not saved. Every other command can be undone, in reverse order, until you quit. The undo history is not saved, so after a restart `u` has nothing to undo, but your trades and watchlists are still there.

### Function screens

Like a market terminal, you can open a screen about one security by typing its function code. Either order works: `des aapl` or `aapl des`. A screen fills the right side in place of the quote and chart. `j` and `k` scroll it, Escape closes it, and `u` undoes opening it.

| Command | Screen |
|---|---|
| `des SYM` | Company description: sector, industry, country, website, market cap, P/E, forward P/E, dividend yield, beta, 52-week range, employees and the business summary |
| `hp SYM` | Historical prices: six months of daily open, high, low, close, change and volume, newest first. Narrow terminals show only close, change and volume |
| `cn SYM` | Company news: recent headlines with date and publisher, newest first. The selected story's link shows at the bottom |
| `gp SYM` | Price graph: the normal quote and chart |
| `fa SYM` | Financial analysis: revenue, net income and diluted EPS for the last four fiscal years, then the latest year's revenue growth and net margin |
| `anr SYM` | Analyst recommendations: this month's strong buy to strong sell counts as text bars, the consensus, and the mean, high and low price targets against the current price |
| `mkt` | Market overview: S&P 500, Dow Jones, Nasdaq, Russell 2000 and VIX, then today's 15 most active US stocks |

Below 100 columns, MKT leaves out the change column and FA heads its net income column "Profit". If Yahoo has no data for a screen (`fa SPY`: an ETF has no income statement), the status line says why and the view stays as it was.

Function screens need live data. With `--offline` each one says so. A screen loads its data once when it opens, and `r` reloads it along with the prices.

## Saved files

The app writes three CSV files to `user/` after every change and when you quit. The folder is created on the first save and is ignored by Git.

- `watchlists.csv` has the header `list,symbol` and one row per symbol in list order. A row with an empty symbol keeps an empty list.
- `portfolio.csv` has the header `starting_cash,cash` and one row.
- `transactions.csv` has the header `side,symbol,quantity,price`, one row per trade, oldest first. The side is `buy` or `sell`.

Positions are not stored. On startup the app replays the trades on top of the starting cash to rebuild them, and checks the result against the saved cash. If any user file is malformed, or `transactions.csv` has trades but `portfolio.csv` is missing, the status line names the file, and saving is turned off so nothing is overwritten. Missing or empty files otherwise count as a first run. To start over, delete `user/`.

## Live data

The C++ never talks to the network. `LiveDataSource` runs `tools/fetch.py` with the interpreter in `.venv/` (or `python3`), waits for it, and reads the files it writes into `cache/`, using the same CSV reader as the sample data with tabs as the separator, because company names contain commas. `cache/` is ignored by Git.

- `cache/quotes.tsv` has `symbol`, `name`, `last` and `prev_close` for the symbols just fetched. `last` is the newest daily close, which during market hours is the current price.
- `cache/history/<SYMBOL>.tsv` has `date` and `close` for the last year of trading days.
- `cache/search.tsv` has `symbol`, `name` and `exchange` for the last search.
- `cache/names.tsv` remembers company names, which are slow to look up.
- `cache/research/<SYMBOL>/` holds the function screens' files: `profile.tsv` (one `field`, `value` row per item, so a missing item is just an empty value), `bars.tsv` (`date`, `open`, `high`, `low`, `close`, `volume`), `news.tsv` (`date`, `title`, `publisher`, `link`), `financials.tsv` (`year`, `revenue`, `net_income`, `eps`, up to four years) and `analysts.tsv` (one row: `symbol`, the five rating counts, `recommendation`, `target_mean`, `target_high`, `target_low`, `current`).
- `cache/research/market/` holds `indices.tsv` and `mostactive.tsv`, with the same columns as `quotes.tsv`.

A number Yahoo does not have is written as an empty field and read as `std::nullopt`, so it shows as missing, never as 0.

Symbols and search text become arguments to another program, so the app refuses anything outside a small set of characters before running it, and quotes every argument for the shell. `yfinance` is unofficial and Yahoo limits how often it can be called without publishing the limits, so a fetch can fail. A failure at startup switches to the sample data for the session. A failure later (one `quote` or `refresh`) shows the error and keeps the prices you had, so live and sample prices are never mixed.

Each fetch takes one to a few seconds, and the screen waits for it. The script gives up after 30 seconds, so a stalled connection cannot freeze the app for longer than that.

## Sample data

The bundled data lives in `data/`. `quotes.csv` has the header `symbol,name,last,prev_close`. Each `history/<SYMBOL>.csv` has the header `date,close` and 90 weekday closes from 2026-08-14 to 2026-12-17. Each quote's `last` and `prev_close` equal the last two closes of its history, and a test checks this.

## Code layout

```
src/core/       domain models and services, no FTXUI
src/storage/    CSV reading and writing, the CSV data source, save and load
src/commands/   palette commands with undo, and the registry that runs them
src/ui/         the FTXUI app, layout, palette and panels
tests/          one test executable for core, storage and the chart
tools/          fetch.py, the Python script that downloads live data
data/           fictional sample market data
```

The layers only call downward. The UI calls the services in `core`, and `core` knows nothing about the UI or about files. The build enforces the rule that `src/core/` never includes FTXUI. The `core` library does not link FTXUI, so such an include fails to compile.

`AsciiChart` sits in `src/ui/` but is a plain function from prices, width and height to lines of text, with no FTXUI include. The test executable compiles it directly.

### Design patterns

`MarketDataService` loads data through the `IDataSource` interface, which is the Strategy pattern. `CsvDataSource` reads the sample files and `LiveDataSource` runs the Python script. The service does not know which one it has, and the tests swap in fake sources the same way.

The function screens use the same pattern through a second interface, `IResearchSource`, with `LiveResearchSource` and `OfflineResearchSource` behind it. It is separate from `IDataSource` so a price source does not have to know about news or financials. `ResearchService` caches its answers, and each screen is a `FunctionPanel` that `Workspace` shows through the base class.

`FallbackDataSource` is also an `IDataSource`, wrapping the live source and the sample source (the Decorator pattern). It passes calls to the live source until that fails at startup, then to the sample source.

Every palette action that changes state is an `ICommand` with `execute()` and `undo()` (the Command pattern). `CommandRegistry` turns a typed line into a command through one factory lambda per verb, runs it, and keeps it for undo.

`PortfolioManager` notifies its observers after every trade, revert or load. `PortfolioPanel` is an observer and redraws from a snapshot that it refreshes only when notified, so the Observer pattern is what makes a buy show up at once.

`StorageRepository` is the only class that knows the file formats, as in the Repository pattern. `PortfolioManager` and `WatchlistManager` never touch files.

### Ownership

`main.cpp` builds the data source (the fallback wrapper owning the live and sample sources through `unique_ptr`s, or only the sample source with `--offline`) and hands it to `TerminalApp` as a `unique_ptr`, which moves it into `MarketDataService`. `process::run` owns its `popen` pipe through a `unique_ptr` whose deleter calls `pclose`, so the pipe is closed even if reading throws. `TerminalApp` owns the services, the workspace, the palette and the command registry as plain members. The order of those members matters: C++ builds members top to bottom and destroys them bottom to top, so the services are built before the panels that hold references to them and outlive them.

The workspace owns the four panels by value and keeps raw `IPanel*` pointers to them for Tab order. Panels hold references to the services they read. The command registry is the only owner of executed commands, in a `std::vector<std::unique_ptr<ICommand>>`. `PortfolioManager` keeps raw, non-owning `IObserver*` pointers, and `PortfolioPanel` removes itself in its destructor. Classes that others point into delete their copy constructor, so a copy can never leave a stale pointer behind. Nothing uses `shared_ptr`.

Every one of these choices has a one-line comment above it in the code saying why.

## Who wrote what

The first line of every source file names its owner.

| Person | Area | Main files |
|---|---|---|
| Aman Kazi | Terminal shell, navigation, palette, UI integration, the function screen framework and the DES, HP and CN screens, build | `src/main.cpp`, `src/ui/` (except `AsciiChart` and Raby's three screens), `src/commands/`, `CMakeLists.txt` |
| Adib Rouf | Market data models, sample and live data, research data, chart | `Quote`, `PriceHistory`, `SearchResult`, `Research.h`, `IDataSource`, `IResearchSource`, `MarketDataService`, `ResearchService`, `Csv`, `CsvDataSource`, `LiveDataSource`, `FallbackDataSource`, `LiveResearchSource`, `OfflineResearchSource`, `Process`, `tools/fetch.py`, `AsciiChart`, `data/`, `test_csv.cpp`, `test_chart.cpp`, `test_live.cpp`, `test_research*.cpp`, the fake fetch scripts |
| Raby Meelar | Watchlists, portfolio, saving, the FA, ANR and MKT screens, docs | `WatchlistManager`, `PortfolioManager`, `Position`, `Transaction`, `IObserver`, `StorageRepository`, `FinancialsPanel`, `AnalystPanel`, `MarketPanel`, `test_portfolio.cpp`, this README |

`tests/TestRunner.h` and `tests/test_main.cpp` are shared.

## Changes from the handoff

The interface sketches in `HANDOFF.md` changed in a few places during the build:

- `MarketDataService::load()` was added, so a bad data file is reported in the status line. If loading happened in the constructor, it would throw while `TerminalApp` was being built.
- `WatchlistManager` gained `hasList()`, `pinSymbol()` and `moveSymbol()`. Pinning is in the MVP, and `moveSymbol()` lets undo put a removed or pinned symbol back where it was.
- `PortfolioManager::restore()` takes the starting cash and the trade list, and `startingCash()` was added, because positions are rebuilt from the trades.
- Function screens (phases 6 and 7) were also outside the original MVP. They added `IResearchSource`, `ResearchService`, `FunctionPanel` and `OpenFunctionCommand`.
- Live data (phase 5) was outside the original MVP. `IDataSource` gained `fetchQuotes()`, `search()` and `label()`, and `MarketDataService` gained `refresh()`, `ensure()` and `lookup()`.
- `RemoveFromWatchlistCommand` and `PinSymbolCommand` were added for `watch remove` and `watch pin`, and `CommandRegistry::run()` returns a small `Result` with the message and whether it succeeded.
- `Format` and `Theme` were added under `src/ui/` for number formatting and the colour palette.

See `docs/DEMO.md` for the demo script.
