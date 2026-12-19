<!-- Owner: Raby Meelar (docs), shared by all three -->
# Demo script

Each person drives the part they wrote and names the C++ idea behind it. Start from a clean state so the numbers below match what appears on screen.

```bash
rm -rf user && cmake --build build && ./build/terminal_lite
```

Use a terminal of at least 110 by 30 so the chart has room.

## 1. Aman: the shell and navigation

1. Point at the four panels and the status line, which says the data is simulated.
2. Press `j` a few times. The quote and chart follow the watchlist cursor.
3. Press `Tab` to move the coloured border between panels, and `?` to open help. Escape or any letter except `q` closes it.
4. Talking point: `TerminalApp` owns everything as members, and the member order decides construction and destruction order. Panels hold references to services that are guaranteed to outlive them.

## 2. Adib: market data and the chart

1. Type `/quote nvda` and press Enter. The quote shows NVDA at 159.52, up 2.66%.
2. Point at the chart: the high and low labels, the date range, and the day count in the title. Widen the terminal and the chart shows more days.
3. Talking point: `MarketDataService` reads through the `IDataSource` interface (Strategy), and the tests use a fake data source in its place. `AsciiChart` is a pure function, so it is tested without a terminal.

## 3. Raby: the portfolio

1. Type `/buy aapl 10`. The portfolio panel updates at once: cash 98,012.60 and a row for AAPL 10.
2. Type `/buy aapl 100000`. The status line says there is not enough cash, and nothing changes.
3. Type `/watch add tech NVDA`, then `/watch add tech AAPL`, then `/watch pin tech AAPL`. The panel switches to the `tech` list with AAPL first.
4. Talking point: cash and positions are rebuilt by replaying the trade list, and every change is made on copies and kept only if nothing throws. `PortfolioPanel` refreshes because `PortfolioManager` notifies it (Observer).

## 4. Aman: undo

1. Press `u`. The status line says "Undid watch pin tech AAPL" and AAPL moves back to second place.
2. Press `u` again. AAPL leaves the list.
3. Talking point: each command is an `ICommand` object that knows how to reverse itself, and the registry owns them in a vector of `unique_ptr`. Undo history lives in memory only.

## 5. Raby: saving across a restart

1. Press `q`, then start the app again with `./build/terminal_lite`.
2. Press `l` to show `tech`. It holds NVDA, and the AAPL position and the cash are back.
3. Talking point: `StorageRepository` is the only class that knows the file formats (Repository). Open `user/transactions.csv` to show the one saved trade.

## If something goes wrong

A message in red in the status line names the file and line that failed to load. Deleting `user/` resets the saved state. The bundled files in `data/` are never written to.
