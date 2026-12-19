<!-- Owner: shared (all three) -->
# Tutorial: what to do, and how to use every feature

This has three parts. Part 1 is the team checklist from now until the presentation. Part 2 is a hands-on walkthrough of the app, with the exact result you should see after each step. Part 3 maps every key and command to the C++ functions it runs, so you can answer "what happens when I type this?".

## Part 1: what each of us does next

Do these in order. All three of you do all of them unless a step names a person.

1. Get the code on your machine. Aman shares the `bergTerm/` folder (a zip, or the Git repo once Aman pushes it). Nobody edits code from here on without telling the other two.
2. Build it once (Part 2, step 1). If it fails on WSL, send the error to the group before the day of the demo. It has only been tested on macOS so far.
3. Do the whole walkthrough in Part 2 yourself. It takes about 15 minutes. Each person should be able to drive the app, not only their own part.
4. Read `docs/explain/OVERVIEW.md`, then your own script: `AMAN.md`, `ADIB.md` or `RABY.md`. Open each file the script mentions and find the code it describes.
5. Practise out loud. Say your script to someone (or to the wall) with the code open. Then answer the "likely questions" at the end of your script without reading the answers.
6. Cross-review one module you did not write: Aman takes `PortfolioManager`, Adib takes `ChartPanel` and `CommandRegistry`, Raby takes `Csv`. Spend 10 minutes with its owner going through it.
7. Rehearse `docs/DEMO.md` together once, start to finish, from a clean state (`rm -rf user`). Each person drives their own part.
8. On the day, build before you walk in, keep a terminal at least 110 by 30, and start with `rm -rf user` and use `--offline` so the numbers match the demo script. Show live data at the end, as its own part, so a slow or blocked connection cannot spoil the rest.

## Part 2: hands-on walkthrough

Every step says what to type and what you should see. If what you see differs, stop and look at Part 3 to work out why. That is good practice for the questions.

### Step 1: build and test

From the `bergTerm/` folder, first set up Python for live data (once):

```bash
python3 -m venv .venv
```

```bash
.venv/bin/pip install -r tools/requirements.txt
```

Then build:

```bash
cmake -S . -B build
```

```bash
cmake --build build
```

The first configure downloads FTXUI, so it needs the internet and takes a minute. Then run the tests:

```bash
./build/tests
```

You should see `All tests passed`. If a test fails, the line names the test and what was checked.

### Step 2: start from a clean state

Steps 2 to 10 use the sample data, so the numbers below are exactly what you will see. Step 11 is live data.

```bash
rm -rf user && ./build/terminal_lite --offline
```

`user/` is where your trades and watchlists are saved. Deleting it gives you a fresh 100,000.00 account and no watchlists. `--offline` means the bundled sample prices, which never change.

You should see four panels. On the left, the watchlist (all ten symbols) above the portfolio (cash 100,000.00, no positions). On the right, the quote for AAPL above its chart. At the bottom, the status line says `Loaded 10 symbols`, the label says the data is simulated, and a row of key hints sits below it.

### Step 3: move around with the keyboard

1. Press `j` three times. The highlighted row moves down to AMZN, and the quote and chart switch to AMZN. `k` moves back up. The arrow keys do the same.
2. Press `Tab`. The coloured border moves from the watchlist to the next panel. Press it until the watchlist is highlighted again. `j` and `k` only move the selection while the watchlist has focus.
3. Press `?`. The help screen lists every key and command. Press Escape to close it.
4. Make the terminal window wider. The chart shows more days, and the title says how many.
5. Make it very small. Below 70 by 20 characters the app shows the size it needs. Make it bigger again and it comes back.

### Step 4: look up a symbol

Press `/` to open the palette at the bottom, then type:

```
quote nvda
```

and press Enter. The quote panel shows NVDA at 159.52, up 2.66%, and the chart shows NVDA. The status line says `open NVDA`. `chart nvda` does exactly the same thing. Case does not matter.

Press `u`. The status line says `Undid open NVDA` and the quote goes back to the symbol you had before. Yes, even looking something up can be undone.

### Step 5: buy and sell

Every trade happens at the symbol's last price. Type `/` then:

```
buy aapl 10
```

The status line says `buy AAPL 10`. The portfolio panel changes immediately: cash 98,012.60 (100,000 minus 10 times 198.74) and a row for AAPL with 10 shares.

Now sell half:

```
sell aapl 5
```

Cash becomes 99,006.30 and AAPL shows 5 shares. The total value stays at 100,000.00 because the sample prices never move while the app runs.

### Step 6: see what errors look like

Try each of these. Each one shows a red message in the status line and changes nothing.

| Type | You should see |
|---|---|
| `buy aapl 100000` | not enough cash, with how much you need and how much you have |
| `sell msft 1` | not enough shares of MSFT |
| `buy aapl ten` | quantity must be a positive whole number. Usage: buy SYM QTY |
| `buy zzzz 1` | unknown symbol ZZZZ |
| `fly` | Unknown command 'fly'. Press ? for the list of commands. |

Notice the difference: when you type the command wrong, the message ends with the usage line. When the command is fine but cannot happen (not enough cash), it does not.

### Step 7: watchlists

```
watch add tech NVDA
```

A list called `tech` is created with NVDA in it, and the watchlist panel switches to show it.

```
watch add tech AAPL
```

```
watch add tech MSFT
```

Now `tech` has NVDA, AAPL, MSFT in that order. Move MSFT to the top:

```
watch pin tech MSFT
```

Then remove NVDA:

```
watch remove tech NVDA
```

With the watchlist focused, press `h` or `l` to switch between "all symbols" and each of your lists.

List names may use letters, digits, `-` and `_`. Try `watch add my,list AAPL` to see the error.

### Step 8: undo

Press `u` several times and watch each step reverse, newest first:

1. NVDA comes back to `tech`, in the spot it was removed from.
2. MSFT goes back to third place.
3. MSFT leaves the list, then AAPL, then the `tech` list itself disappears, because the command that made it is undone.
4. The `sell aapl 5` is undone (back to 10 shares, cash 98,012.60), then the buy (no position, cash 100,000.00).

When there is nothing left, the status line says `Nothing to undo`. Typing `undo` in the palette does the same as `u`.

### Step 9: saving across a restart

1. Do `buy aapl 10` and `watch add tech NVDA` again.
2. Press `q` to save and quit. (When the palette is open, `q` is just a letter; close it with Escape first.)
3. Look at the saved files:

```bash
cat user/transactions.csv
```

You should see the header `side,symbol,quantity,price` and one row, `buy,AAPL,10,198.74`. `user/portfolio.csv` has the starting cash and current cash, and `user/watchlists.csv` has `tech,NVDA`.

4. Start the app again with `./build/terminal_lite --offline`. The AAPL position, the cash and the `tech` list are all back. Press `u`: `Nothing to undo`, because undo history is kept in memory only.

The app also saves after every change, so a crash loses nothing.

### Step 10: see how bad files are handled

This is a good one to show if asked about error handling.

1. Quit the app. Open `user/portfolio.csv` in an editor and change the cash number to something wrong, like `5`.
2. Start the app. The status line says `user/portfolio.csv: cash 5.00 does not match the trades (98012.60)`, then that saving is off until this is fixed (a narrow terminal may cut the end of the line). Press `q` and check: your file still says 5, because nothing was saved over it.
3. Quit and run `rm -rf user` to reset.

Do not edit files in `data/` for this. If you do, put them back exactly, for example by copying the folder first and restoring it.

### Step 11: live data

Prices here are real and change, so your numbers will differ from anyone else's.

1. Start fresh with live data: `rm -rf user && ./build/terminal_lite`. The terminal prints `Fetching live prices...` for a few seconds, then the app opens. The right side of the status line says `Live prices from Yahoo Finance, may be delayed`.
2. Open a ticker that is not in the starting ten: `/quote pltr`. It takes a second to fetch, then the quote and a one-year chart appear.
3. Search by company name: `/search johnson`. The watchlist panel turns into a results list titled `Search johnson, Enter opens`. Press `j` to move, then Enter to load one. `h` or `l` returns to the normal list.
4. Buy something new: `/buy pltr 10`. It trades at the live price.
5. Press `r`. The status line says how many quotes were refreshed, and the portfolio total uses the new prices.
6. Try `/quote zzzzq`. The status line says there is no data for ZZZZQ.
7. Try `/quote aa;ls`. It is refused as not a valid symbol, before anything runs. This is the check that stops typed text from becoming a shell command.
8. Quit and start again. The PLTR position is back with a live price, even though PLTR is not in the starting ten, because the app fetches every saved symbol at startup.

### Step 12: function screens

These need live data, so start without `--offline`.

1. Type `/des aapl`. The right side becomes Apple's company description: sector, market cap, P/E, 52-week range and the business summary. Press `j` a few times to scroll down to the summary.
2. Type `/aapl hp` (terminal order works too). A table of six months of daily prices appears, newest first. `j` and `k` move the highlighted row. Make the window narrow and the table drops the open, high and low columns.
3. Type `/cn tsla`. Recent Tesla headlines appear with date and publisher. Move with `j` and the link of the selected story shows at the bottom.
4. Press `u`. You are back on the HP screen for AAPL. Press `u` again for DES.
5. Press Escape. The quote and chart come back.
6. Type `/fa aapl`. Four years of revenue, net income and EPS appear, then revenue growth and net margin for the latest year.
7. Type `/anr msft`. Analyst rating counts show as bars, then the price targets with how far each is from the current price.
8. Type `/mkt`. The major indices appear, then today's most active stocks. `j` and `k` move through the list.
9. Type `/fa spy`. SPY is an ETF with no income statement, so the status line says so and the screen stays on MKT.
10. Start with `--offline` and type `/des aapl`. The status line says DES needs live data, and the screen does not change.

To see the fallback, temporarily rename `.venv` (`mv .venv .venv_off`) and start the app. Python without `yfinance` fails, so the status line says the sample data is in use and why. Rename it back with `mv .venv_off .venv`.

## Part 3: what each key and command runs

Read this with the code open. Each line is the chain of function calls, top to bottom. Owners are in brackets.

### Starting the app

1. `main()` builds a `CsvDataSource`. Unless you passed `--offline`, it also builds a `LiveDataSource` and wraps both in a `FallbackDataSource`. The result moves into `TerminalApp` [Aman].
2. The `TerminalApp` constructor moves the source into `MarketDataService` and calls `registerCommands()`. `run()` then calls `loadData()` [Aman].
3. `loadData()` calls `MarketDataService::load()`, which calls `loadQuotes()` on the source [Adib]. With live data, `FallbackDataSource::loadQuotes()` tries `LiveDataSource::loadQuotes()` and, if that throws, uses `CsvDataSource::loadQuotes()` from then on.
4. Then `StorageRepository::loadWatchlists()` and `loadPortfolio()` [Raby]. If both succeed, `canSave_` becomes true, and `loadSavedSymbols()` fetches any saved symbol that is not loaded yet.
5. `run()` starts the FTXUI loop. Every frame, the renderer lambda calls `Workspace::render()`, which calls each panel's `render()` through `IPanel*` [Aman].

### Keys

- `j`, `k`, arrows: `handleKey()` passes the key to `Workspace::handleEvent()`, which sends it to the focused panel. `WatchlistPanel::handleEvent()` moves the cursor. If the watchlist used the key, `Workspace` calls `selectFromWatchlist()`, which reads `WatchlistPanel::selectedSymbol()` and passes it to `Workspace::selectSymbol()`, so the quote and chart panels show it.
- `h`, `l`: `WatchlistPanel::handleEvent()` cycles through "all symbols" and `WatchlistManager::listNames()` [Raby].
- `Tab`: `handleKey()` calls `Workspace::focusNext()`, which steps through `focusOrder_`.
- `/`: `handleKey()` calls `CommandPalette::open()`. From then on every key goes to `CommandPalette::handleEvent()` until Enter or Escape.
- `u`: `handleKey()` calls `runLine("undo")`. `CommandRegistry::run()` sees the word `undo` and calls `CommandRegistry::undo()`, which calls `undo()` on the newest command. Then `runLine()` calls `saveAll()`.
- `r`: `handleKey()` calls `runLine("refresh")`, which calls `TerminalApp::refresh()`. That calls `MarketDataService::refreshAll()`, which calls `fetchQuotes()` on the data source for every loaded symbol, then `Workspace::marketChanged()` so the portfolio total is recomputed.
- Enter with the watchlist focused: `handleKey()` reads `Workspace::watchlistSymbol()` and calls `runLine("quote " + symbol)`.
- `?`: sets `showHelp_`, and the renderer draws `renderHelp()` on top.
- `q`: the `CatchEvent` lambda in `run()` calls `saveAll()` and exits the loop.
- Resize: nothing special. The next frame reads `ftxui::Terminal::Size()` and recomputes the chart area.

### Commands

When you press Enter in the palette, `handleKey()` calls `CommandPalette::takeSubmitted()` and passes the text to `runLine()`, which calls `CommandRegistry::run()`. `run()` splits the words, finds the factory for the first word, and calls it. The factory checks the words and builds a command object. Then `run()` calls `execute()`, stores the command for undo, and returns a message. `runLine()` shows the message and calls `saveAll()`.

Before building `quote`, `chart`, `buy`, `sell` or `watch add`, the factory calls `TerminalApp::requireQuote()`. That calls `MarketDataService::ensure()`, which fetches the symbol from the data source if it is not loaded yet. With live data: `LiveDataSource::fetchQuotes()` checks the symbol with `isValidSymbol()`, runs `fetch.py quotes` through `process::run()`, and reads `cache/quotes.tsv`.

What `execute()` and `undo()` do for each command:

- `quote` and `chart`: `OpenSymbolCommand`. Execute remembers the current symbol and calls `Workspace::selectSymbol()`. Undo selects the remembered one.
- `buy`: `BuyCommand`. Execute looks up the price with `MarketDataService::find()` [Adib] and calls `PortfolioManager::buy()` [Raby]. That calls `trade()`, which runs `applyTrade()` on copies, commits, and calls `notifyObservers()`. `PortfolioPanel::onPortfolioChanged()` then refreshes its snapshot. Undo calls `PortfolioManager::revert()`.
- `sell`: `SellCommand`, the same chain with `PortfolioManager::sell()`.
- `watch add`: `AddToWatchlistCommand`. Execute calls `WatchlistManager::createList()` if the list is new, then `addSymbol()`. Undo calls `removeSymbol()`, or `removeList()` if it created the list.
- `watch remove`: `RemoveFromWatchlistCommand`. Execute remembers the index, then calls `removeSymbol()`. Undo calls `addSymbol()` and `moveSymbol()` back to that index.
- `watch pin`: `PinSymbolCommand`. Execute remembers the index, then calls `pinSymbol()`. Undo calls `moveSymbol()`.
- `search`: handled in `runLine()`, which calls `TerminalApp::search()`. That calls `MarketDataService::lookup()`, which calls the data source's `search()`. With live data that is `LiveDataSource::search()`, which checks the text with `isValidQuery()`, runs `fetch.py search` through `process::run()`, and reads `cache/search.tsv`. The results go to `Workspace::showSearchResults()`.
- `help` is handled in `runLine()` before the registry, and `undo` at the top of `CommandRegistry::run()`. Neither has a factory, because neither is a command that can itself be undone.

After a successful `watch` command, `runLine()` also calls `Workspace::showWatchlist()` so the list you changed is on screen.

### Saving

`saveAll()` does nothing unless `canSave_` is true. Otherwise it calls `StorageRepository::saveWatchlists()` and `savePortfolio()` [Raby], which build rows and call `csv::writeFile()` [Adib]. That writes a `.tmp` file and renames it over the real one.

### Try it yourself

Pick any line above, open the files it names, and follow the calls with your editor's "go to definition". If you can trace `buy aapl 10` from the keypress to the number changing in the portfolio panel, you can answer almost any question about how the project fits together.
