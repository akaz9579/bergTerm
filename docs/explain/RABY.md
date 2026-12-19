<!-- Owner: Raby Meelar -->
# Raby: watchlists, the portfolio and saving

My files: `src/core/Position.h`, `Transaction.h`, `IObserver.h`, `WatchlistManager.h/.cpp`, `PortfolioManager.h/.cpp`, `src/storage/StorageRepository.h/.cpp`, `tests/test_portfolio.cpp`, `README.md`, `docs/DEMO.md`.

Walk through them in this order: the small types, the portfolio (the biggest idea), the Observer part, watchlists, then saving.

## 1. The small types

- `Position` is a struct: symbol, quantity, average cost per share.
- `Transaction` is one trade: a `Side` (an `enum class` with `Buy` and `Sell`), symbol, quantity and price. `enum class` keeps the names scoped (`Side::Buy`), so they cannot clash with anything else and do not convert to `int` by accident.
- `IObserver` is the Observer interface: one pure virtual `onPortfolioChanged()` and a virtual destructor.

## 2. `PortfolioManager`: the main idea

Say this first: cash and positions are never edited directly. They are always the result of replaying the trade history on top of the starting cash.

That one decision makes three things simple:

- Undo is exact. `revert(t)` removes one trade from the list and replays the rest. If you sold all your shares, the old position and its average cost come back, because they are rebuilt from the earlier buys.
- Loading is simple. The files only need the starting cash and the trade list; positions are rebuilt.
- A broken history is caught. If a replay hits a sell for shares you do not have, it throws.

### `applyTrade` and `replay`

`applyTrade(t, cash, positions)` is a `static` private function. It applies one trade to the cash and positions it is given:

- It first rejects a quantity or price that is not positive. `buy` and `sell` already check, but replayed trades come from a file someone might edit by hand.
- A buy checks the cash (with a tiny tolerance of 1e-9 so spending exactly all of it is not rejected by rounding), then either adds a new position or updates the existing one. The new average cost is the total paid divided by the total shares. It also guards against the share count overflowing an `int`.
- A sell checks you hold enough shares, subtracts them, and removes the position if it reaches zero. Selling never changes the average cost.

`replay(startingCash, trades, cash, positions)` resets the cash and positions and calls `applyTrade` for each trade.

These take the cash and positions as reference parameters on purpose, because they always work on scratch copies, never on the members directly.

### `buy` and `sell`: the strong exception guarantee

Both call one private function, `trade()`:

1. Validate: quantity and price must be positive, or it throws `std::invalid_argument`.
2. Copy `cash_` and `positions_` into local variables and apply the trade to the copies. If it fails (not enough cash or shares), `applyTrade` throws `std::runtime_error` and the members were never touched.
3. Call `transactions_.reserve(size + 1)`. If the vector needs more memory and cannot get it, it fails here, before anything changed.
4. Commit: assign the copies to the members and push the trade. None of these steps can throw.
5. Notify the observers.

Say: this is the strong exception guarantee. Either the trade happens completely, or the portfolio is exactly as it was. The test `testRejectedTrades` checks that a rejected buy and sell leave cash, positions and history unchanged.

### `revert`

```cpp
auto match = std::find_if(transactions_.rbegin(), transactions_.rend(),
                          [&t](const Transaction& other) { return sameTrade(t, other); });
```

It searches from the back with reverse iterators, because undo should remove the most recent matching trade. It turns the reverse iterator into a normal index with `distance(match, rend) - 1`, copies the history, erases that one trade from the copy, and replays the copy. Only if the replay succeeds does it move the copies into the members. So a revert that would break a later trade (undoing a buy whose shares were later sold) throws and changes nothing.

### `restore` and `totalValue`

`restore(startingCash, trades)` is how a saved portfolio comes back. It replays into scratch variables first, then commits. It takes the trades by value so the caller can move the vector in.

`totalValue(market)` adds cash plus each position's shares times its last price from Adib's `MarketDataService::find`. If a symbol has no quote, it falls back to the average cost.

Copying a `PortfolioManager` is deleted. A copy would carry the observer pointers and notify panels that never registered with it.

## 3. The Observer part

- `addObserver(o)` ignores `nullptr` and duplicates, so each observer is notified exactly once.
- `removeObserver(o)` uses the erase-remove idiom: `std::remove` moves the others forward and returns where the leftovers start, and `erase` drops them. Removing something that is not there does nothing.
- `notifyObservers()` loops over a copy of the vector. If an observer removed itself while being notified, looping over the real vector would break the loop's iterators.

The pointers are raw and do not own anything. The observers live elsewhere (the portfolio panel is owned by the workspace) and must remove themselves in their destructors, which `PortfolioPanel` does.

Notification happens after every successful `buy`, `sell`, `revert` and `restore`, and never after a rejected one.

## 4. `WatchlistManager`

It stores `std::map<std::string, std::vector<std::string>> lists_`, list name to symbols in order. A `std::map` keeps its keys sorted, so `listNames()` comes out alphabetical for free.

- `createList` rejects an empty or duplicate name with `std::invalid_argument`.
- `addSymbol` rejects a duplicate symbol. `removeSymbol` rejects one that is not there.
- `moveSymbol(list, symbol, index)` takes the symbol out and inserts it at `index`, clamped to the end. `pinSymbol` is `moveSymbol(..., 0)`. Aman's undo for remove and pin uses `moveSymbol` to put a symbol back where it was.
- Every function that takes a list name throws `std::out_of_range` for an unknown list.

That last check is in a private helper, `listFor(name)`, which exists twice: a non-const version returning a modifiable reference (for add, remove, move) and a const version returning a const reference (for `symbols()`). C++ picks the right one based on whether the object is const. That is const overloading, and it keeps the error message in one place.

## 5. `StorageRepository` (the Repository pattern)

Say: this is the only class that knows how things are stored. `PortfolioManager` and `WatchlistManager` never touch files, so we could switch to a database by changing this one class.

The three files in `user/`:

- `watchlists.csv`, header `list,symbol`, one row per symbol in order. A list with no symbols is saved as a row with an empty symbol, so empty lists survive a restart.
- `portfolio.csv`, header `starting_cash,cash`, one row.
- `transactions.csv`, header `side,symbol,quantity,price`, oldest first.

Positions are not saved, because they are rebuilt by replaying the trades.

Saving details:

- `ensureFolder()` creates `user/` with `std::filesystem::create_directories` if needed.
- Prices are written with 15 significant digits. A price that came from a CSV field like `198.74` then prints back as exactly `198.74` and reads back as the same `double`.
- Writing goes through Adib's `csv::writeFile`, which writes a temporary file and renames it, so a crash mid-save cannot corrupt the old file.
- The two save functions are `const` because they only read the folder name.

Loading details:

- `hasData(path)` is true only if the file exists and is not empty. A missing or empty file means a first run.
- One exception: if `transactions.csv` has trades but `portfolio.csv` is missing, that is an error. Otherwise the next save would write an empty portfolio over the trades.
- A bad side (not `buy` or `sell`) or a bad number throws with the file name and line.
- The trades are first replayed into a scratch `PortfolioManager` called `check`. Its cash must match the saved cash within one cent. Only if everything passes does the real portfolio get the trades. A hand-edited file that does not add up is rejected without touching the real portfolio.

When loading fails, the app turns saving off (`canSave_` in Aman's `TerminalApp`), so the bad file is kept for someone to fix.

## 6. The FA, ANR and MKT screens (`src/ui/functions/`)

These are three function screens, each a subclass of Aman's `FunctionPanel`. Workspace owns one of each by value and shows the open one through the base class, which is runtime polymorphism.

- `FinancialsPanel` (FA) shows up to four fiscal years of revenue, net income and EPS, newest first, then the latest year's revenue growth and net margin.
- `AnalystPanel` (ANR) shows this month's rating counts as `#` bars scaled to the largest count, the consensus, and the mean, high and low price targets with the percent from the current price. If Yahoo leaves out the current price, it uses the quote `MarketDataService` already has.
- `MarketPanel` (MKT) shows five indices, then the 15 most active stocks; `j` and `k` move through them. The indices are required, but the most active list is optional: if only that fetch fails, the screen still opens and says why.

Say: each screen's `load()` fetches into local variables first and only then moves them into members. If the fetch throws, the screen is unchanged, the same strong exception guarantee as `PortfolioManager::trade()`. `render()` only draws that copy (a snapshot by value), so it never fetches and never throws, and `refresh` clearing the cache cannot leave the screen holding a dangling reference.

Missing numbers are `std::optional`: an empty field in the file becomes `std::nullopt` and shows as "n/a", never as 0. Below 100 columns MKT drops its change column and FA calls net income "Profit", so everything fits at the 70-column minimum.

## 7. The tests (`test_portfolio.cpp`)

- Buy and sell arithmetic, including the weighted average cost (10 shares at 10 plus 10 at 20 gives an average of 15).
- Rejected trades: insufficient cash, insufficient shares, selling with no position, zero or negative quantity, zero price, each leaving the portfolio unchanged.
- Revert: undoing a buy, undoing a sell-out (the position comes back with its old average cost), reverting a trade that is not in the history, and a revert that would break a later trade.
- Restore: replaying trades, and rejecting a negative quantity or price from a file.
- Observers: a `CountingObserver` test double counts notifications. It checks that duplicates are ignored, rejected trades do not notify, and removed observers are not notified.
- Watchlists: create, duplicates, unknown list, pin, move, remove, sorted names.
- Storage: a full save-and-load round trip, missing files, empty files, trades without `portfolio.csv`, and a hand-edited cash value that does not match the trades.

`test::throws<std::runtime_error>(lambda)` is a small template in `TestRunner.h` that returns true if calling the lambda throws that exception type.

## Likely questions and answers

Why does each screen copy its data instead of keeping a reference into ResearchService?
`refresh` calls `ResearchService::clear()`, which destroys the cached data. A reference would then dangle. The copy belongs to the screen, so it stays valid until the next `load()`.

Why `std::optional<double>` and not 0 for a missing number?
0 is a real value (a company can have zero net income). `std::nullopt` says "Yahoo did not give us this", and the screen shows "n/a".

What is the strong exception guarantee, and where do you provide it?
If an operation throws, the object is left exactly as it was before. `buy`, `sell`, `revert` and `restore` all do the work on copies and only assign to the members once nothing else can throw.

Why rebuild positions by replaying instead of editing them?
It makes undo exact. If you undo a sell that closed a position, editing would have lost the average cost; replaying the earlier buys brings it back.

Why are observers raw pointers and not `shared_ptr`?
The portfolio does not own its observers. Using `shared_ptr` would keep a panel alive just because the portfolio knows about it. A raw pointer plus "remove yourself in your destructor" says exactly who owns what.

Why loop over a copy in `notifyObservers`?
An observer may call `removeObserver` from inside `onPortfolioChanged`. That changes the vector during the loop and would break the iterators. The copy is not affected.

What does erase-remove do?
`std::remove` does not shrink the vector. It shifts the elements to keep to the front and returns an iterator to the leftover tail. `erase` then deletes that tail.

Why two versions of `listFor`?
One for const objects returning a const reference, one for non-const returning a modifiable one. `symbols()` is a const function, so it can only call the const version.

Why check the saved cash at all if you replay the trades?
It catches a file that was edited or half-written. If the trades and the saved cash disagree, something is wrong, and loading should stop before the bad state is shown or saved again.
