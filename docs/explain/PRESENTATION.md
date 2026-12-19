# Final presentation scripts

This is a script for each slide in the final deck (21 slides), grouped by presenter. "Say" is what you speak, written to be read out loud; don't read it word for word if you can help it. "Know" is the background you need if someone asks a question. Code names are in backticks so you can find them in the repo.

## Running order

| # | Slide | Presenter | Hand-off line at the end |
|---|---|---|---|
| 1 | Bloomberg Terminal Lite (cover) | Aman | |
| 2 | Contents | Aman | |
| 3 | Our team | Aman | |
| 4 | Our project | Aman | |
| 5 | Inspired by the Bloomberg Terminal | Aman | "Adib will show you how it's put together." |
| 6 | Tools and technologies | Adib | |
| 7 | Three layers that only call downward | Adib | "Aman built the top layer, so he'll walk you through it." |
| 8 | The terminal shell | Aman | |
| 9 | Commands with undo | Aman | |
| 10 | The function screens | Aman | "The data on these screens comes from Adib's layer." |
| 11 | One interface, swappable data sources | Adib | |
| 12 | How live data gets in | Adib | |
| 13 | Research data and the chart | Adib | "Raby will cover what you can do with that data: the portfolio." |
| 14 | The simulated portfolio | Raby | |
| 15 | Watchlists and saving | Raby | |
| 16 | FA, ANR and MKT | Raby | |
| 17 | Design patterns and ownership | Raby | |
| 18 | Testing | Raby | |
| 19 | Roadmap | Raby | "Aman will show it running." |
| 20 | Live demo | Aman | |
| 21 | Thank you | All three | |

That works out to Aman 10 slides, Adib 5, Raby 6. At about a minute per slide, plus two or three minutes of demo, the talk runs about 23 minutes. If you have less time, shorten the Know-heavy slides (8, 12, 17) first, not the demo.

## Before you present

- Build the night before on the laptop you'll present from, and run the tests:

```bash
cmake --build build && ./build/tests
```

- Make the terminal window big (at least 100 columns wide) and the font large enough for the back row. The app works down to 70 by 20, but some screens use a compact layout below 100 columns.
- Run `./build/terminal_lite` once before the talk so the live data cache is warm.
- Delete `user/` first if you want the demo to start with $100,000 and no trades. Do it before the talk, never during it.
- Have `./build/terminal_lite --offline` ready in case the room's Wi-Fi blocks Yahoo Finance.
- Decide who clicks the slides. Simplest is that whoever is speaking clicks.

---

## Aman

### Slide 1: cover

**Say:** "Hi, we're Aman, Adib and Raby, and this is Bloomberg Terminal Lite. It's a market terminal that runs inside your terminal window, written in C++17. You drive it entirely from the keyboard, the way professionals use the real Bloomberg Terminal. I'll introduce the project, then each of us will walk through the part we built."

**Know:** Keep this short. The project name in the code and README is "Terminal Lite"; the slide says "Bloomberg Terminal Lite". Either is fine to say.

### Slide 2: contents

**Say:** "Here's the plan. I'll cover the team and what we built, and Adib explains the tools and the architecture. Then we each present our own part: me on the shell and commands, Adib on the data, Raby on the portfolio and saving. Raby also closes with design patterns, testing and our roadmap, and I'll finish with a live demo."

**Know:** Nothing to add. Don't read the table out row by row.

### Slide 3: our team

**Say:** "We split the project by layer, so each of us owns code we can explain in depth. I built everything you see and type: the layout, the command palette, the commands with undo, and the framework for the research screens, plus three of those screens. Adib built where the data comes from: sample data, live data from Yahoo Finance, and the chart. Raby built the portfolio, the watchlists, saving and loading, and three more research screens. Every source file names its owner on its first line."

**Know:**
- Owner comments: open any file in `src/` and line 1 says who owns it. That's how the instructor can check who wrote what.
- Where our parts meet: `BuyCommand` (Aman) calls `PortfolioManager::buy` (Raby) with a price from `MarketDataService` (Adib). Be ready to explain your side of that.

### Slide 4: our project

**Say:** "The idea is a lite Bloomberg Terminal. The real one lets you look up any security by typing a ticker and a short function code. It's a paid product, so students rarely get to try that way of working. Ours is a C++ app drawn in the terminal with a library called FTXUI. You type commands like 'des AAPL' into a palette, and anything that changes your data can be undone. For the course, the goal was to use what we learned in C++ (ownership with unique_ptr, RAII, exception safety and design patterns) in a program people would actually use."

**Know:**
- What it does overall: quotes, a price chart, watchlists, a simulated portfolio with fake money, and seven research screens. It uses live Yahoo Finance data, or bundled sample data offline.
- Don't quote a price for the real Bloomberg Terminal; we never checked one.

### Slide 5: inspired by the Bloomberg Terminal

**Say:** "On the left is the real Bloomberg Terminal, on the right is ours. We copied its way of working. On Bloomberg you type a ticker, then a function code, then press GO. In ours you can type 'AAPL DES' in the same order, or 'des AAPL' with the command first, then Enter. DES, HP, CN, GP, FA and ANR are Bloomberg's own codes. MKT is our own market overview." *(Hand off:)* "Adib will show you how it's put together."

**Know:**
- Ticker-first input works because `TerminalApp::runLine` rewrites "AAPL DES" into "des AAPL" before running it.
- We only claim the codes match Bloomberg's names. The screens are much simpler than Bloomberg's.

### Slide 8: the terminal shell

**Say:** "This is the main screen. Four panels: watchlist above portfolio on the left, the quote above its chart on the right. Tab moves between panels, slash opens the command palette, r refreshes prices, u undoes, and q saves and quits. In the code, one class called TerminalApp owns everything (the data services, the panels, the palette and the command registry) as plain member variables. The order of those members matters, and I'll explain why if you ask. It also works in a terminal as small as 70 by 20 characters."

**Know:**
- Member order: C++ constructs members in the order they're declared and destroys them in reverse. The services are declared before `workspace_`, so they exist before the panels that hold references to them, and they're destroyed after.
- Copying is turned off: `TerminalApp` and `Workspace` `= delete` their copy constructors, because panels point into them, and a copy would leave those pointers aimed at the old object.
- The workspace owns the panels by value and keeps raw `IPanel*` pointers for Tab order. Those pointers don't own anything.
- Smaller than 70 by 20, the app shows the size it needs and waits.

### Slide 9: commands with undo

**Say:** "Every action that changes your data (a buy, a sell, a watchlist change, opening a screen) is an object with two methods, execute and undo. That's the Command pattern. When you type a line, the CommandRegistry looks up the verb and builds the right command with a small factory function. It runs it and keeps it. Press u, and the newest command undoes itself. You can see that on the left: I buy, add to a watchlist, then undo both, newest first. If you type something wrong, the status line shows the correct usage and nothing changes."

**Know:**
- History is `std::vector<std::unique_ptr<ICommand>>` inside `CommandRegistry`. `unique_ptr` because the registry is the only owner.
- A command only goes into history if `execute()` succeeds. A failed buy (not enough cash) is never recorded, so undo never tries to reverse something that didn't happen.
- `search` and `refresh` only change what's on screen, so they aren't commands and can't be undone.
- Undo history isn't saved. After a restart there's nothing to undo, but your trades and watchlists are still there.

### Slide 10: the function screens

**Say:** "These are the research screens, our version of Bloomberg's functions. I built the shared framework and three screens: DES for the company description, HP for six months of prices, and CN for company news. Each screen is a FunctionPanel. When it opens, it fetches its data once and copies it in. Drawing the screen never touches the network, so the interface never freezes while it redraws. Opening a screen is itself a command, so u takes you back to what you were looking at." *(Hand off:)* "The data on these screens comes from Adib's layer."

**Know:**
- Strong guarantee in `load()`: it builds the new data in local variables first, then moves it into the members. If the fetch throws, the screen still shows its old data.
- `OpenFunctionCommand` saves the previous view (`Workspace::View`) so undo can restore it. Escape closes a screen without undo.
- The workspace owns all six screen objects by value and just switches which one is showing.
- `j` and `k` scroll a screen; `r` reloads it along with the prices.

### Slide 20: live demo

**Say:** "Let me show it running." Then do the steps below, saying what you do as you type.

1. `./build/terminal_lite`, then wait a few seconds for prices.
2. `/` `quote NVDA`: "the quote and chart switch to NVIDIA."
3. `/` `des NVDA`, scroll with `j`: "the company profile."
4. `/` `anr NVDA`: "analyst ratings, Raby's screen."
5. `/` `mkt`: "the market overview."
6. `/` `buy NVDA 5`: "the portfolio updates right away; that's the Observer pattern."
7. `u`: "and undo reverses the buy."

**Know:**
- If a fetch fails or the Wi-Fi is blocked, say so calmly, quit with `q`, and restart with `--offline`. Everything except the research screens works on sample data.
- Don't type a symbol you haven't tried before the talk.

---

## Adib

### Slide 6: tools and technologies

**Say:** "Here's what we built with. The app is C++17, compiled with all the common warnings on, and it builds with zero warnings. The only C++ library we use is FTXUI, which draws the boxes and handles the keyboard. CMake downloads it automatically the first time you build. It builds on macOS, and on Windows through WSL. Live prices come from Yahoo Finance through a small Python script using the yfinance library, which our C++ program runs. The tests are their own program and need neither FTXUI nor the internet. And we worked in Git, with feature branches merged into main."

**Know:**
- Why Python: there's no simple free C++ API for Yahoo Finance. Running a small script keeps networking and JSON parsing out of our C++, which only reads the files the script writes. Python is the only dependency we added beyond FTXUI, and the app still runs without it, on sample data.
- yfinance is pinned to version 1.9.0 in `tools/requirements.txt`, because other versions return some fields in different units.

### Slide 7: three layers

**Say:** "The code has three layers, and calls only go downward. The top layer is the screen and the commands. The middle is the core, the actual logic: market data, watchlists, the portfolio. The bottom reads and writes files. The key rule is that the core never includes FTXUI, so the logic doesn't depend on the user interface. That isn't just a convention: CMake builds the core as its own library that doesn't link FTXUI, so an FTXUI include there wouldn't even compile. That's also why our tests can build without FTXUI. The Python script sits outside all of this and just writes files." *(Hand off:)* "Aman built the top layer, so he'll walk you through it."

**Know:**
- The targets in `CMakeLists.txt`: `core` and `storage` are static libraries, `terminal_lite` is the app, and `tests` is the test program.
- `AsciiChart` lives in `src/ui/` but uses no FTXUI, so the tests compile it directly.

### Slide 11: one interface, swappable data sources

**Say:** "MarketDataService is where every quote and price history comes from. It talks to an interface called IDataSource and never knows which source is behind it. That's the Strategy pattern. We have two real sources: CsvDataSource reads sample data for ten stocks bundled with the app, and LiveDataSource gets Yahoo Finance data through the Python script. FallbackDataSource is the clever one: it's also an IDataSource, and it wraps the other two. If live data can't load at startup, it switches to the sample data, so the app always starts. That's the Decorator pattern. Running with --offline skips live data completely, and our tests plug in fake sources the same way."

**Know:**
- Ownership: `main.cpp` creates the sources with `std::make_unique`. `FallbackDataSource` owns both through two `unique_ptr`s, and `MarketDataService` owns whichever source it gets. There's one owner at each step, so `unique_ptr`, never `shared_ptr`.
- The fallback is permanent for the session: if live fails at startup, it stays on sample data, so live and sample prices are never mixed.
- The interface methods: `loadQuotes`, `loadHistory`, `fetchQuotes`, `search`, `label`.

### Slide 12: how live data gets in

**Say:** "Our C++ never talks to the network itself. It runs the Python script with popen, waits for it to finish, and reads the tab-separated files it writes into a cache folder, using the same reader as the sample data. Three things matter here. First, RAII: the pipe to the script is held in a unique_ptr with a custom deleter that closes it, so it's closed even if reading throws. Second, safety: a stock symbol ends up as an argument to another program, so we only allow a short list of characters and quote everything for the shell. That means nobody can type a symbol that runs commands. Third, failure: if a fetch fails, you see the script's error and keep the prices you had. And the script gives up after 30 seconds, so a dead connection can't freeze the app."

**Know:**
- RAII code: `process::run` in `src/storage/Process.cpp` holds the pipe in `std::unique_ptr<FILE, PipeCloser>`. On success it calls `pclose(release())` itself to read the exit code with `WEXITSTATUS`.
- Allowed symbol characters (`LiveDataSource::isValidSymbol`): 1 to 15 characters from letters, digits and `. - ^ =`. So `AAPL; rm -rf x` is refused before anything runs, and a test checks that.
- The 30-second limit is a watchdog thread in `fetch.py` that exits the script.
- Tabs, not commas, because company names contain commas.

### Slide 13: research data and the chart

**Say:** "The research screens get their data through a second interface, IResearchSource. We kept it separate so the price source doesn't need to know about news or financials. ResearchService sits in front of it and caches every answer, so reopening a screen is instant. A failure is never cached, so you can just try again, and a refresh clears the cache. When Yahoo doesn't have a number, we store it as std::nullopt, and the screen shows n/a instead of a misleading zero. On the right is the chart. It's a plain function: prices, width and height go in, lines of text come out. Since it doesn't use FTXUI, the tests check its output directly." *(Hand off:)* "Raby will cover what you can do with that data: the portfolio."

**Know:**
- Caching is one template function, `cached(map, key, loader)`, in `ResearchService.cpp`, used for every kind of research data.
- `OfflineResearchSource` is the offline strategy: every method says it needs live data.
- `std::optional<double>` is why "missing" and "zero" are different. A P/E of 0 would be a lie.

---

## Raby

### Slide 14: the simulated portfolio

**Say:** "You start with $100,000 of fake cash and trade at the current price. Three ideas are behind it. First, trades are the record: we never save your positions. On startup we replay every saved trade on top of the starting cash, then check the result against the saved cash. Second, buy and sell give the strong exception guarantee: a trade either completely happens, or the portfolio is exactly as it was. Third, the Observer pattern: after every trade the manager notifies its observers, and the portfolio panel is one of them, so it redraws immediately."

**Know:**
- How the guarantee works in `PortfolioManager::trade()`: validate, copy cash and positions into locals, apply the trade to the copies (that's where "not enough cash" throws), reserve room in the history vector, then move the copies into the members. The members are untouched until everything that can fail is done. `testRejectedTrades` checks this.
- Observers are raw, non-owning `IObserver*` pointers. `PortfolioPanel` removes itself in its destructor, so the manager never calls into a destroyed panel.
- Why replay: one source of truth. Saved positions could disagree with the trade history; replayed ones can't.

### Slide 15: watchlists and saving

**Say:** "Watchlists: 'watch add tech NVDA' creates the list tech if it doesn't exist. 'watch remove' takes a symbol off, and 'watch pin' moves it to the top. Each can be undone, and undo puts the symbol back exactly where it was. For saving we used the Repository pattern. StorageRepository is the only class that knows our file formats. The portfolio and watchlist classes never touch a file. It writes three CSV files after every change. And if a file is corrupted when we load, the status line names the file and saving turns off, so we never overwrite your data with a broken copy."

**Know:**
- The files in `user/`: `watchlists.csv`, `portfolio.csv` (starting cash and cash), `transactions.csv` (one row per trade).
- `WatchlistManager::moveSymbol` exists for undo: undoing a remove or a pin puts the symbol back at its old index.
- To start fresh, delete `user/`.

### Slide 16: FA, ANR and MKT

**Say:** "These are the three research screens I built, on Aman's framework and Adib's research data. FA is financial analysis: revenue, net income and earnings per share for the last four years, then revenue growth and net margin. ANR is analyst recommendations: how many analysts rate the stock a buy, hold or sell, shown as text bars, plus the price targets against today's price. That's the screenshot on the right. MKT is the market overview: the S&P 500, Dow, Nasdaq, Russell 2000 and VIX, and the 15 most active US stocks today. If Yahoo has no data for a screen, for example FA on an ETF like SPY, the status line explains why and the view stays as it was."

**Know:**
- Growth and margin divide by revenue, so both check for missing or zero revenue first: no division by zero.
- Missing values show as "n/a" (from Adib's `std::nullopt`), never 0.
- On narrow terminals FA heads its net income column "Profit" and MKT drops the change column, so everything fits at 70 columns.
- An ETF like SPY has no income statement, which is why `fa SPY` fails with a message.

### Slide 17: design patterns and ownership

**Say:** "Here are the five patterns in one place. Strategy, for swappable data sources. Decorator, for the fallback. Command, for undo. Observer, for the portfolio panel. Repository, for saving. On ownership, every object has exactly one owner, so we use unique_ptr or plain members, and nothing uses shared_ptr. Raw pointers and references never own anything, and they only point at objects that outlive them. And every ownership decision has a one-line comment in the code explaining why."

**Know:**
- "Why no shared_ptr?" Because nothing has more than one owner. `shared_ptr` would hide who's responsible for an object's lifetime and cost a reference count we don't need.
- Classes that others point into, like `TerminalApp` and `Workspace`, delete their copy constructor, so a copy can't leave a dangling pointer.
- Ownership chain, top to bottom: `main` → `TerminalApp` (owns services by value) → `MarketDataService` owns the data source (`unique_ptr`) → `Workspace` owns the panels by value → panels hold references to services → `CommandRegistry` owns executed commands (`unique_ptr`).

### Slide 18: testing

**Say:** "Our tests are one program that prints 'All tests passed', or lists each failure. They cover CSV reading, the chart, the portfolio and replaying trades, live data, and the research parsers. They don't need the internet: small shell scripts stand in for the Python script and write canned files, including deliberately broken ones. That lets us test the error paths: empty and malformed files, missing numbers, refused symbols and failed fetches."

**Know:**
- Run with `./build/tests`. Exit code 0 means pass, 1 means failure.
- The fake scripts are `tests/fake_fetch.sh`, `fake_research6.sh` and `fake_research7.sh`. Special symbols like `FAIL`, `EMPTY` and `JUNK` make them misbehave on purpose.
- We wrote our own small test helper (`check(...)`) instead of a framework, to avoid another dependency.

### Slide 19: roadmap

**Say:** "We built this in phases. Phases one to four were our minimum product, all on sample data: quotes, the chart, watchlists, the portfolio, saving, the palette and undo. Phase five added live data from Yahoo Finance, with search, refresh and the offline fallback. Phase six added the function screen framework and the first three screens. Phase seven added FA, ANR and MKT. Six and seven were built on separate branches at the same time and then merged into main." *(Hand off:)* "Aman will show it running."

**Know:** Live data and the research screens went beyond our original proposal. If asked what we'd add next: more function codes, or charts on the research screens. Only say ideas you'd actually want to defend.

---

## Slide 21: thank you (all three)

Aman says "Thank you, we're happy to take questions." Then whoever owns the topic answers:

- **Aman:** the shell, panels, keys, palette, commands and undo, the function screen framework, DES, HP, CN, the build.
- **Adib:** data sources, sample data, live data and fetch.py, research data, caching, the chart.
- **Raby:** the portfolio, trades, watchlists, saving and loading, FA, ANR, MKT.

If a question crosses two areas, the first person answers their side and hands over: "and Raby can tell you what happens inside buy."

## Questions anyone might get

- **Why C++ for this?** It's the course language, and the project shows the parts of C++ we studied: RAII, `unique_ptr`, exception guarantees, and interfaces with virtual functions.
- **Is the data real?** With live data, yes: Yahoo Finance, which can be delayed. With `--offline`, it's fictional sample data for ten stocks.
- **Can you lose real money?** No. The portfolio is simulated; there's no connection to any broker.
- **What was hardest?** Answer from your own experience. Good honest options: getting exception safety right in trades (Raby), safely running an outside program from C++ (Adib), fitting every screen in a 70-column terminal (Aman).
- **What happens if Yahoo is down?** At startup the app falls back to sample data. Later, a failed refresh shows the error and keeps the prices you already had.
