<!-- Owner: Aman Kazi -->
# Aman: the shell, navigation, palette and commands

My files: `src/main.cpp`, everything in `src/ui/` except `AsciiChart`, everything in `src/commands/`, and `CMakeLists.txt`.

Walk through them in this order. It follows what happens when the program starts and then when you type a command.

## 1. The build (`CMakeLists.txt`)

- FTXUI comes in through `FetchContent`, pinned to v6.1.9. FTXUI needs C++17, so the project uses C++17 where the lectures used C++14.
- There are four targets. `core` and `storage` are static libraries with no FTXUI. `terminal_lite` is the app. `tests` links only `storage` (which pulls in `core`) and compiles `AsciiChart.cpp` directly.
- Because `core` does not link FTXUI, writing an FTXUI include under `src/core/` would fail to compile. That is how the "core never knows about the UI" rule is enforced, not just promised.
- `-Wall -Wextra` is on for our code. The build has no warnings.
- `TERMINAL_LITE_ROOT` is a compile definition set to the project folder, so the app finds `data/` and `user/` from any working directory.

## 2. `main.cpp`

Three lines matter:

```cpp
std::unique_ptr<IDataSource> source = std::make_unique<CsvDataSource>(root + "/data");
TerminalApp app(std::move(source), root + "/user", startingCash);
return app.run();
```

Say: main builds the one thing that is chosen at startup, the data source, and hands it over. The variable type is `unique_ptr<IDataSource>`, the base class, so the app only knows the interface. `std::move` is required because a `unique_ptr` cannot be copied; after the move, `source` is empty and the app is the owner.

## 3. `TerminalApp` (`ui/TerminalApp.h/.cpp`)

This is the whole running app.

Members, in declaration order: `market_`, `watchlists_`, `portfolio_`, `storage_`, `workspace_`, `palette_`, `registry_`, then status fields.

Say: C++ constructs members top to bottom and destroys them bottom to top. The panels inside `workspace_` hold references to the services, so the services must be declared first. The registry is declared last because its commands hold references to everything above it; it is destroyed first, so no command outlives what it points to.

`TerminalApp` deletes its copy constructor and copy assignment. Panels and commands hold references into it, so a copy would leave them pointing at the original.

The constructor moves the data source into `market_`, but copies `userDir` into `storage_`. That copy is deliberate: the constructor body still reads `userDir` afterwards to work out the project folder for shortening paths in error messages. A move would leave it empty.

### Registering commands (`registerCommands`)

Each verb gets a factory lambda that captures `this` and builds a command from the words after the verb:

```cpp
registry_.add("buy", "buy SYM QTY", [this](const std::vector<std::string>& args) {
    requireArgs(args, 2);
    return std::unique_ptr<ICommand>(
        std::make_unique<BuyCommand>(portfolio_, market_, toUpper(args[0]), parseQuantity(args[1])));
});
```

Say: the factory only checks the words and builds the object. It throws `std::invalid_argument` for bad words. Capturing `this` is safe because the registry is a member, so it can never outlive the app. `quote` and `chart` share one lambda, `openSymbol`, which is copied into both registrations. The `watch` factory checks list names, because a comma in a name would break the CSV file.

### Loading (`loadData`)

Market data loads inside a `try`. A bad file throws `std::runtime_error` with the file name and line, and the message goes to the status line instead of crashing. Then the user files load in a second `try`. The `canSave_` flag only becomes true if they load cleanly. If a saved file is broken, saving stays off, so quitting never overwrites the user's data with an empty portfolio.

### Keys (`handleKey` and `run`)

`run()` builds two FTXUI pieces:

- `Renderer([this] { ... })` draws the screen each frame: the workspace, the status line and the palette, plus the help box on top when it is open. Below 70 by 20 characters it shows a "make the terminal larger" message instead.
- `CatchEvent(renderer, [this, &screen](Event event) { ... })` gets every key. `q` saves and quits, but only when the palette is closed, so you can type a `q` in a command. Everything else goes to `handleKey`.

`handleKey` routes in priority order: the palette gets every key while open; then the help box; then `/`, `?`, `u` and `Tab`; anything left goes to the workspace.

`screen` is captured by reference because it is a local variable that lives until `screen.Loop(app)` returns, which is after the last time the lambda can run.

## 4. `Workspace` and `IPanel`

`IPanel` is an abstract base class with `title()`, `render(bool focused)` and `handleEvent()`, all pure virtual, and a virtual destructor.

`Workspace` owns the four panels as plain members and keeps a `std::vector<IPanel*> focusOrder_` pointing at them. Say: the panels are owned by value because the workspace is their only owner and they never move. The vector holds raw pointers that do not own anything; it exists so Tab can cycle and `framed()` can draw any panel through the base class. That is runtime polymorphism: `panel->render()` calls the right subclass.

Copying a `Workspace` is deleted, because `focusOrder_` points at its own members and a copy would point into the original.

`framed()` draws the border and title around a panel, using the accent colour for the focused one. Panels only return their contents, so borders are never nested. It renders the content before the title, because the chart panel works out its day count while drawing.

`render()` also tells the chart how much room it has. It reads the terminal size with `ftxui::Terminal::Size()` and subtracts the fixed sizes around the chart: the 40-column left side, the 7-row quote panel, the 2 bottom rows, borders and padding.

## 5. The panels (`ui/panels/`)

- `WatchlistPanel` shows either a watchlist or all symbols. `j`/`k` move a cursor, which is clamped in both `render` and `handleEvent` in case the list shrank (for example after an undo). `h`/`l` cycle through "all symbols" and each list. It remembers the current list by name, not by pointer, so removing a list cannot leave a dangling pointer.
- `QuotePanel` reads one `Quote` through `market_.find()`, which returns a raw pointer that may be null. The pointer is non-owning and only used during the frame.
- `ChartPanel` calls Adib's `renderAsciiChart` and adds the high and low labels and the dates. It catches errors from a malformed history file and keeps them in a `std::map<std::string, std::string> failures_`, so a bad file is read once, not every frame. Its `market_` reference is non-const because `history()` caches on first use.
- `PortfolioPanel` inherits from both `IPanel` and `IObserver`. It registers with the portfolio in its constructor and removes itself in its destructor. It keeps a snapshot (cash, total, positions) and only refreshes it in `onPortfolioChanged()`. That snapshot is why a buy appears immediately: the portfolio notifies, the panel refreshes.

## 6. The palette (`CommandPalette`)

It only collects text. While open it takes every key so nothing leaks to the panels. Enter moves the text into `submitted_` and closes; `takeSubmitted()` moves it out to the caller and leaves it empty. Backspace removes a whole UTF-8 character: bytes of the form `10xxxxxx` are continuation bytes, so it pops those first and then the lead byte.

## 7. Commands (`src/commands/`)

`ICommand` has `execute()`, `undo()` and `name()`, plus a virtual destructor because commands are deleted through `unique_ptr<ICommand>`.

Each concrete command stores exactly what it needs to reverse itself:

| Command | Remembers | Undo does |
|---|---|---|
| `BuyCommand`, `SellCommand` | `done_`, a copy of the trade | `portfolio_.revert(done_)` |
| `AddToWatchlistCommand` | whether it created the list | removes the list, or just the symbol |
| `RemoveFromWatchlistCommand` | the symbol's old index | adds it back, then moves it to that index |
| `PinSymbolCommand` | the old index | moves it back |
| `OpenSymbolCommand` | the previously selected symbol | selects it again |

The services are held as references because `TerminalApp` owns them and they outlive every command.

## 8. Live data in the UI

- `main.cpp` reads `--offline`. Without it, it builds a `LiveDataSource` (using `.venv/bin/python3` if it exists) and wraps it and the `CsvDataSource` in a `FallbackDataSource`, then moves that into `TerminalApp`. The app only ever sees an `IDataSource`.
- `requireQuote(symbol)` is called by the `quote`, `chart`, `buy`, `sell` and `watch add` factories. It calls `MarketDataService::ensure()`, which fetches the symbol if it is not loaded yet. So any ticker works, not just the starting ten. `buy` and `sell` parse the quantity first, so a typo never waits on the network.
- `search NAME` and `refresh` (also the `r` key) are handled in `runLine()`, like `help`. They only change what is on screen, so they are not commands: nothing to undo, nothing to save.
- Search results show in the watchlist panel, which keeps its own copy of them (`showSearchResults` takes the vector by value and moves it in). Enter with the watchlist focused runs `quote` on the row under the cursor, which loads it.
- After a refresh, `Workspace::marketChanged()` calls `PortfolioPanel::refresh()`. The portfolio only notifies its observers when trades change, not when prices change, so the panel has to be told.
- `loadSavedSymbols()` runs after the user files load and fetches any saved watchlist or portfolio symbol that is not in the starting ten, so a PLTR position has a price after a restart.
- The right side of the status line comes from `market_.sourceLabel()`, so it always says whether prices are live or sample.

## 9. Function screens (DES, HP, CN and the framework)

- `FunctionPanel` is an `IPanel` with two more virtual functions: `code()` ("DES") and `load(symbol)`. Workspace owns one of each of the six screens by value, keeps `std::vector<FunctionPanel*> functions_` (non-owning) to find one by code, and `active_` (non-owning) for the open one. When a screen is open, `visiblePanels()` returns watchlist, portfolio and that screen instead of quote and chart, so Tab, focus and drawing all work through the base class.
- `showFunction(code, symbol)` calls `load()` first and only changes `active_` after it succeeds, so a failed fetch leaves the screen as it was.
- `OpenFunctionCommand` (and now `OpenSymbolCommand`) store a `Workspace::View`, the symbol, open screen and its symbol, before executing. Undo calls `restoreView`, so `u` steps back through screens.
- One factory per code is made by a lambda that returns a lambda: the outer one takes the code, and the inner one captures `this` plus its own copy of the code by value. `runLine` turns terminal order ("AAPL DES") into "des AAPL", so both work. `gp` is the normal chart.
- My three screens: `DescriptionPanel` (DES, labelled fields that wrap, summary scrolls with `focusPositionRelative` inside a `yframe`), `HistoryPanel` (HP, a table with a highlighted row; it reads the terminal width and drops open, high, low, then volume, so it fits at 70 columns) and `NewsPanel` (CN, headlines with the selected story's link at the bottom). Each `load()` copies its data into members by value, and `render()` only draws that copy.

## 10. `CommandRegistry`

- `Factory` is `std::function<std::unique_ptr<ICommand>(const std::vector<std::string>&)>`, so any lambda with that shape can be registered.
- `run()` splits the line with `istringstream >>`, looks up the verb, and handles errors separately. If the factory throws `std::invalid_argument` (bad words), the message gets the usage line added. ("Usage: buy SYM QTY"). If it throws anything else (a live fetch failing), the message is shown alone. If `execute()` throws (not enough cash, say), the message is shown as is, and the command is not added to history.
- On success the command is moved into `history_`, which is its only owner.
- `undo()` calls `undo()` on the newest command first and only pops it if that worked. If undo throws, the command stays, so nothing is lost.
- `run()` never throws. Every error comes back as a `Result` with `ok == false`, which `TerminalApp` shows in red.

## Likely questions and answers

Why `unique_ptr` for the data source and the commands, and not `shared_ptr`?
Each has exactly one owner (the market service, the registry). `shared_ptr` would add reference counting and hide who is responsible for deleting.

What happens if `registry_` were declared first in `TerminalApp`?
It would be destroyed last, after the services. Its commands hold references to those services, so during destruction they would briefly refer to destroyed objects. Today nothing touches them in their destructors, but the order makes it impossible.

Why are the panels in `focusOrder_` raw pointers, and is that safe?
They do not own anything; the `Workspace` owns the panels as members. The pointers live inside the same object as the panels, so they can never outlive them, and copying is deleted so they can never point into another object.

Why does `PortfolioPanel` need a virtual destructor in its base?
It is a `IPanel` and an `IObserver`. Both bases have virtual destructors, so deleting through either base runs `~PortfolioPanel`, which unregisters it. Without that, the portfolio could keep a dangling pointer.

What does capturing `this` in a lambda mean, and when is it dangerous?
The lambda stores the object's address and uses members through it. It is dangerous if the lambda outlives the object. Here every lambda is stored in a member (`registry_`) or used inside `run()`, so the object always outlives it.

Why separate factory errors from execute errors?
Factory errors mean the user typed the command wrong, so the usage line helps. Execute errors mean the command was fine but the action is not possible, so the usage line would be noise.

How does undo know what to undo for a buy?
`BuyCommand` stores a copy of the trade in `done_` when it executes, then passes it to `PortfolioManager::revert`, which removes that trade and replays the rest.
