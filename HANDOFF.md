# Handoff: Bloomberg Terminal Lite (CSE 3150 course project) context

Drop this file in the repo root. Read all of it before writing code.

## Project in one paragraph

A keyboard-first C++ terminal workspace for exploring market data. It shows quotes, recent price history as an ASCII chart, watchlists, and a simulated portfolio with simulated trades, driven by a command palette. All data is local sample data for the MVP. The UI uses FTXUI. Team: Aman Kazi, Adib Rouf, Raby Meelar. The proposal scored 100, so stay inside its scope.

## Ground rules from the course

The course is CSE 3150 (C++ Essentials) at UConn. These rules shape how you should write code.

- AI-generated code is allowed for this project. The instructor then tests each student on specific modules of the code, so every student must be able to explain what they submit.
- Write code a student can explain. Prefer plain, readable C++ over clever C++. Avoid template metaprogramming, SFINAE, concepts, and exotic library features. Lambdas, STL containers and algorithms, `unique_ptr`, `shared_ptr`, references, virtual functions, and exceptions are all fair game because the course covered them.
- Above every ownership decision (raw pointer, reference, `unique_ptr`, `shared_ptr`, copy), add a one-line comment saying why that choice was made.
- Work in small steps. After each step, tell the user what you built, which design pattern or C++ concept it uses, and what a likely exam question about it would be.
- Do not add dependencies beyond FTXUI without asking.

## Scope

### MVP

- Quote lookup and bundled sample history
- Watchlists (create, edit, pin symbols) with keyboard navigation
- ASCII price chart
- Command palette
- Simulated trades and a saved portfolio, with save and load across runs
- Simulated data is labeled as simulated on screen

### Stretch (only after the MVP is done and tested)

- Optional public market-data adapter behind the same data-source interface
- News panel or richer chart indicators

If anything you are about to build is not in the MVP list, stop and ask first.

## Architecture

Three layers that stay separate. UI calls domain services. Domain services never know about the UI. Persistence sits behind a repository.

Hard rule: nothing under `src/core/` may include an FTXUI header.

Design patterns to implement deliberately and name in comments:

- Strategy for `IDataSource` (`CsvDataSource` now, an API source later)
- Command with undo for every palette action that changes state
- Observer so panels update when the portfolio changes
- Repository for `StorageRepository`

Do not add other patterns unless the user asks. State can replace the mode enum in `TerminalApp` only if key handling becomes a tangle of conditionals.

## Ownership and lifetimes

- `main.cpp` builds everything once and passes dependencies through constructors.
- `TerminalApp` owns the `Workspace`, the `CommandPalette`, and the services as members.
- `MarketDataService` owns a `unique_ptr<IDataSource>`.
- Panels hold references to the services they read. Services outlive panels.
- The command history is `std::vector<std::unique_ptr<ICommand>>`.
- `PortfolioManager` keeps non-owning `IObserver*` pointers. Observers must remove themselves in their destructors.
- Use `shared_ptr` only where ownership is truly shared, and justify it in a comment.

## Folder layout

```
terminal-lite/
  CMakeLists.txt
  README.md
  HANDOFF.md
  data/
    quotes.csv
    history/<SYMBOL>.csv
  src/
    main.cpp
    core/
      Quote.h  PriceHistory.h  Position.h  Transaction.h
      IDataSource.h
      MarketDataService.h/.cpp
      WatchlistManager.h/.cpp
      PortfolioManager.h/.cpp
      IObserver.h
    storage/
      Csv.h/.cpp
      CsvDataSource.h/.cpp
      StorageRepository.h/.cpp
    commands/
      ICommand.h
      BuyCommand  SellCommand  AddToWatchlistCommand  OpenSymbolCommand
      CommandRegistry.h/.cpp
    ui/
      TerminalApp.h/.cpp
      Workspace.h/.cpp
      CommandPalette.h/.cpp
      IPanel.h
      panels/  QuotePanel  ChartPanel  WatchlistPanel  PortfolioPanel
      AsciiChart.h/.cpp
  tests/
    test_csv.cpp  test_portfolio.cpp  test_chart.cpp
```

(In this repo the project root is `bergTerm/` rather than `terminal-lite/`.)

## Team responsibilities

The proposal assigns each person an area. The file mapping below follows those areas, and entries marked "suggested" are my placement where the proposal is silent. The proposal also says responsibilities can shift by team agreement, so treat this as the default.

### Aman Kazi: terminal shell, navigation, command palette, UI integration

- `src/main.cpp` (builds and wires every object)
- `src/ui/` (all of it): `TerminalApp`, `Workspace`, `CommandPalette`, `IPanel`, and the four panels
- `src/commands/` (all of it): `ICommand`, the concrete commands, and `CommandRegistry`
- Top-level `CMakeLists.txt` and the FTXUI setup (suggested, since he owns integration)
- Weekly integration of the other two people's modules into the running app

### Adib Rouf: quote and history models, sample data, market-data adapter

- `src/core/Quote.h`, `PriceHistory.h`, `IDataSource.h`, `MarketDataService.h/.cpp`
- `src/storage/Csv.h/.cpp` and `CsvDataSource.h/.cpp`
- `data/quotes.csv` and `data/history/`
- `src/ui/AsciiChart.h/.cpp` as a pure function (suggested, because it consumes his history data and has no FTXUI dependency; Aman's `ChartPanel` just displays its output)
- `tests/test_csv.cpp` and `tests/test_chart.cpp`
- The optional public-data adapter if the stretch goal is ever started

### Raby Meelar: watchlists, simulated portfolio, local persistence, docs

- `src/core/WatchlistManager.h/.cpp`, `PortfolioManager.h/.cpp`, `Position.h`, `Transaction.h`, `IObserver.h`
- `src/storage/StorageRepository.h/.cpp` and the `user/` file formats
- `tests/test_portfolio.cpp`
- `README.md`, the run guide, and the architecture overview

### Shared by all three

- Phase 0: agreeing on the interface headers together
- Design reviews, integration, demo preparation, and peer testing
- Each person reviews and can explain at least one module they did not write, since the instructor may question any of them on any module

## Seams between owners

These are the places where one person's code calls another's, so the interfaces there must not change without all three agreeing.

- `BuyCommand` and `SellCommand` (Aman) call `PortfolioManager` (Raby)
- The panels (Aman) read `MarketDataService` (Adib), `WatchlistManager` and `PortfolioManager` (Raby)
- `PortfolioManager::totalValue` (Raby) takes a `MarketDataService` (Adib)
- `ChartPanel` (Aman) displays the output of `AsciiChart` (Adib)

## Rules for Claude Code about ownership

- Work inside the files of the person you are helping. Ask the user which person they are at the start.
- If a task needs a change in someone else's file, stop and tell the user what change is needed and why, instead of making it.
- Never change an interface header on your own. Propose the change and let the user take it to the team.
- When a seam is involved, write the calling code against the header as it currently exists and use a stub or test double if the other person's implementation is not ready.

## Interface sketches

These are starting points. Write the real headers by hand with the user in Phase 0 and keep them stable afterward. Changing an interface after Phase 0 needs the user's approval, because three people build against them. The real headers now live under `src/`; the sketches below are the original starting point.

```cpp
// core/Quote.h
struct Quote {
    std::string symbol;
    std::string name;
    double last;
    double prevClose;
    double changePct() const;
};

// core/PriceHistory.h
struct PricePoint { std::string date; double close; };
class PriceHistory {
public:
    PriceHistory(std::string symbol, std::vector<PricePoint> points);
    const std::string& symbol() const;
    const std::vector<PricePoint>& points() const;
    std::vector<double> lastN(std::size_t n) const;
};

// core/IDataSource.h
class IDataSource {
public:
    virtual ~IDataSource() = default;
    virtual std::vector<Quote> loadQuotes() = 0;
    virtual PriceHistory loadHistory(const std::string& symbol) = 0;
};

// core/MarketDataService.h
class MarketDataService {
public:
    explicit MarketDataService(std::unique_ptr<IDataSource> source);
    const Quote* find(const std::string& symbol) const;      // nullptr if unknown
    std::vector<Quote> search(const std::string& prefix) const;
    const PriceHistory& history(const std::string& symbol);  // throws if unknown
};

// core/WatchlistManager.h
class WatchlistManager {
public:
    void createList(const std::string& name);
    void removeList(const std::string& name);
    void addSymbol(const std::string& list, const std::string& symbol);
    void removeSymbol(const std::string& list, const std::string& symbol);
    std::vector<std::string> listNames() const;
    const std::vector<std::string>& symbols(const std::string& list) const;
};

// core/IObserver.h
class IObserver {
public:
    virtual ~IObserver() = default;
    virtual void onPortfolioChanged() = 0;
};

// core/PortfolioManager.h
class PortfolioManager {
public:
    explicit PortfolioManager(double startingCash);
    double cash() const;
    const std::vector<Position>& positions() const;
    const std::vector<Transaction>& transactions() const;
    void buy(const std::string& symbol, int qty, double price);   // throws on insufficient cash
    void sell(const std::string& symbol, int qty, double price);  // throws on insufficient shares
    void revert(const Transaction& t);                            // used by command undo
    double totalValue(const MarketDataService& market) const;
    void addObserver(IObserver* o);
    void removeObserver(IObserver* o);
};

// commands/ICommand.h
class ICommand {
public:
    virtual ~ICommand() = default;
    virtual void execute() = 0;
    virtual void undo() = 0;
    virtual std::string name() const = 0;
};

// storage/StorageRepository.h
class StorageRepository {
public:
    explicit StorageRepository(std::string userDir);
    void saveWatchlists(const WatchlistManager&);
    void loadWatchlists(WatchlistManager&);
    void savePortfolio(const PortfolioManager&);
    void loadPortfolio(PortfolioManager&);
};
```

## Data formats

All CSV, read with `fstream` and `stringstream`. Do not add a JSON library.

- `data/quotes.csv` has header `symbol,name,last,prev_close`
- `data/history/<SYMBOL>.csv` has header `date,close`, oldest first
- `user/watchlists.csv`, `user/portfolio.csv`, `user/transactions.csv` are created on first run and written on exit and after state changes

Sample data should cover roughly 8 to 12 well-known tickers with 60 or more days of history each. Mark the data as fictional or sample in the README. A malformed line throws a `std::runtime_error` with the file name and line number. The app catches it at load time and shows it in the status bar instead of crashing.

## Build

- CMake, with FTXUI pulled in through `FetchContent` at a pinned release tag
- Recent FTXUI versions need C++17. Check the pinned version's requirement and set `CMAKE_CXX_STANDARD` to match. The lecture examples used `-std=c++14`, so tell the user if the pinned version forces a newer standard.
- Two targets: `terminal_lite` (the app) and `tests` (links `core` and `storage` only, no FTXUI)
- Tests use plain `assert` or a tiny hand-written runner, not a test framework
- Compile with `-Wall -Wextra`. Warnings count as defects.
- The README must list the exact commands to configure, build, run, and test. The team uses Mac and possibly Windows through WSL 2, so the build has to work on both.

## UI behavior

Layout is a left column with the watchlist above the portfolio, a right area with the quote and chart for the selected symbol, and a bottom bar holding the palette input and key hints. A status line always shows that data is simulated.

### Keys

- `Tab` cycles panels
- Arrow keys or `j`/`k` move selection
- `/` opens the palette
- `u` undoes the last command
- `?` shows help
- `q` quits and saves

### Palette commands for the MVP

- `quote <SYM>`
- `chart <SYM>`
- `watch add <LIST> <SYM>`
- `watch remove <LIST> <SYM>`
- `buy <SYM> <QTY>`
- `sell <SYM> <QTY>`
- `undo`
- `help`

Unknown commands and bad arguments show a readable error in the status line and never crash.

`AsciiChart` is a pure function from a `vector<double>`, a width, and a height to a `vector<std::string>`. Keep it free of FTXUI so it can be tested directly.

## Phases and done criteria

Work one phase at a time. Do not start the next phase until the user confirms.

- **Phase 0, spike.** Get a minimal FTXUI window building through CMake. Write the headers listed above with the user, with stub implementations that compile. Done when the app opens a window on the user's machine and every header compiles.
- **Phase 1, core UI and data.** Shell, panel layout, navigation, `Csv`, `CsvDataSource`, `MarketDataService`, sample data, `QuotePanel`. Done when selecting a symbol shows its real sample quote. Tests for `Csv` pass.
- **Phase 2, domain and commands.** `WatchlistManager`, `PortfolioManager`, `StorageRepository`, `CommandPalette`, `CommandRegistry`, and the commands. Done when buy, sell, and watchlist commands work from the palette and survive a restart. Portfolio tests cover insufficient cash, insufficient shares, and revert.
- **Phase 3, chart, undo, observers.** `AsciiChart`, `ChartPanel`, undo history, observer wiring so panels refresh on portfolio changes. Done when a buy updates the portfolio panel immediately and `u` reverses it. Chart tests pass.
- **Phase 4, polish.** Edge cases (unknown symbol, empty files, zero quantity, very small terminal), README, demo script, final read-through of every file for comments on ownership. Tag the MVP build.
- **Stretch.** Only after Phase 4, and only if the user asks.

## Conventions

- C++ naming follows what the lectures used. Classes in `PascalCase`, methods in `camelCase`, data members with a trailing underscore.
- One class per header and source pair.
- `const` correctness everywhere it applies. The course tests it.
- Mark overriding methods with `override`. Give base classes a virtual destructor.
- No `using namespace std;` in headers.
- Prefer returning values and references over output parameters.
- Commit after each working step with a message saying what changed.
