<!-- Owner: Adib Rouf -->
# Adib: market data, CSV reading, sample data and the chart

My files: `src/core/Quote.h/.cpp`, `PriceHistory.h/.cpp`, `IDataSource.h`, `MarketDataService.h/.cpp`, `src/storage/Csv.h/.cpp`, `CsvDataSource.h/.cpp`, `src/ui/AsciiChart.h/.cpp`, `data/`, `tests/test_csv.cpp`, `tests/test_chart.cpp`.

Walk through them from the data up: the models, then the interface, then the service, then the files, then the chart.

## 1. The models (`Quote`, `PriceHistory`)

`Quote` is a plain struct: symbol, name, last price, previous close. Its one method is `changePct()`, which returns 0 when the previous close is 0 so it never divides by zero.

`PriceHistory` holds a symbol and a `std::vector<PricePoint>` (date and close), oldest first. The constructor takes both by value and moves them into the members:

```cpp
PriceHistory::PriceHistory(std::string symbol, std::vector<PricePoint> points)
    : symbol_(std::move(symbol)), points_(std::move(points)) {}
```

Say: taking by value and moving means a caller passing a temporary pays for no copy at all, and a caller passing a variable pays for exactly one. The getters return `const` references, so callers can read without copying and cannot change anything.

`lastN(n)` returns the newest `n` closes, oldest first, or all of them if there are fewer. It works out the start index as `size - n` when that is positive, otherwise 0, which also handles `n == 0`.

## 2. The Strategy interface (`IDataSource`)

```cpp
class IDataSource {
public:
    virtual ~IDataSource() = default;
    virtual std::vector<Quote> loadQuotes() = 0;
    virtual PriceHistory loadHistory(const std::string& symbol) = 0;
};
```

Say: this is the Strategy pattern. `MarketDataService` only talks to this interface, so where the data comes from is a swappable choice. `CsvDataSource` is the strategy we ship. A live market API would be a second class with the same two methods, and nothing else would change. The tests already swap in a fake. The virtual destructor matters because the service deletes the source through an `IDataSource` pointer.

## 3. `MarketDataService`

It owns its data source through `std::unique_ptr<IDataSource> source_`. One owner, so `unique_ptr`, and the constructor has to `std::move` it in because a `unique_ptr` cannot be copied.

- `load()` is separate from the constructor. If loading happened in the constructor, a bad file would throw while `TerminalApp` was still being built. With a separate `load()`, the app can catch the error and show it in the status line.
- `find(symbol)` returns `const Quote*`, or `nullptr` for an unknown symbol. It uses `std::find_if` with a lambda that captures `symbol` by reference. The pointer does not own anything; it points into `quotes_`, and callers only use it right away.
- `search(prefix)` returns copies of every quote whose symbol starts with the prefix, ignoring case. An empty prefix returns everything, which is how the watchlist panel lists all symbols.
- `history(symbol)` throws `std::out_of_range` for an unknown symbol. Otherwise it loads the history the first time and keeps it in a `std::map<std::string, PriceHistory>` cache. It is not `const` because it changes the cache.

The cache uses `emplace`, not `histories_[symbol] = ...`. `operator[]` default-constructs a value when the key is missing, and `PriceHistory` has no default constructor, so that line would not compile.

## 4. CSV reading and writing (`Csv`)

These are free functions in `namespace csv`, used by my data source and by Raby's `StorageRepository`.

`splitLine` splits on commas with `getline(stream, field, ',')`. Two details:

- It drops a trailing `\r`, so files saved on Windows read correctly (the team may use WSL).
- `getline` produces no field after a final comma, so `"a,b,"` would give two fields. The function adds the empty third field itself.

`readFile(path, expectedHeader)`:

1. Throws if the file cannot be opened, or is empty.
2. Checks that the first line equals the expected header.
3. Checks that every row has as many fields as the header.
4. Allows blank lines only at the end of the file.

Every error is a `std::runtime_error` that starts with `path:line:`, built by a small helper `errorAt`. The blank-line rule exists so callers can compute line numbers as "row index + 2" (one for the header, one because lines count from 1). A blank line in the middle would make every later line number wrong, so it is reported as an error at the blank line.

`toDouble` and `toInt` wrap `std::stod` and `std::stoi`. Two checks on top:

- `stod("12x")` happily returns 12 and stops, so the code checks that the number used the whole field.
- `stod` accepts `nan` and `inf`, which are not prices, so `std::isfinite` rejects them.

`writeFile` writes to `path.tmp`, checks the stream after flushing, and then renames the temporary file over the real one with `std::filesystem::rename`. If the program crashes or the disk fills mid-write, the old file is untouched.

## 5. `CsvDataSource`

It stores the data folder and implements the two interface methods with `override`. `loadQuotes()` reads `quotes.csv` with the header `symbol,name,last,prev_close`, and `loadHistory()` reads `history/<SYMBOL>.csv` with `date,close`. Numbers go through `toDouble`, passing the file name and line, so a bad price produces a message like `data/quotes.csv:5: not a number: 'abc'`.

## 6. The sample data (`data/`)

- Ten well-known tickers: AAPL, MSFT, GOOGL, AMZN, NVDA, META, TSLA, JPM, V, KO.
- 90 weekday closes each, from 2026-08-14 to 2026-12-17.
- The prices are invented. I generated them with a seeded random walk (a fixed seed, so the same files come out every time). The README says the data is fictional, and the app says so on screen.
- Each quote's `last` and `prev_close` equal the last two closes in its history file. A test checks both for every ticker.

## 7. The chart (`AsciiChart`)

```cpp
std::vector<std::string> renderAsciiChart(const std::vector<double>& values,
                                          std::size_t width, std::size_t height);
```

Say: it is a pure function. It takes numbers and a size and returns lines of text, with no FTXUI and no hidden state. That is why it lives in `src/ui/` but can be tested directly, and why Aman's `ChartPanel` only has to display the lines.

It works in three steps:

1. Pick one value per column. Column `c` takes `values[c * (n - 1) / (width - 1)]`. The first column always gets the first value and the last column the last value. If there are fewer values than columns, values repeat (the series stretches); if more, some are skipped (it is sampled).
2. Map each value to a row with a small lambda, `rowFor`. The highest value is row 0, the top. The formula is `(high - value) / (high - low) * (height - 1)`, rounded. If every value is equal, `high == low` would divide by zero, so a flat series goes on the middle row instead.
3. Draw a `*` at each point, and fill the rows between neighbouring points with `|` so a big jump still reads as a connected line.

It returns an empty vector for no values or a zero size. Otherwise it returns exactly `height` strings of exactly `width` characters.

## 8. The tests (`test_csv.cpp`, `test_chart.cpp`)

- We use a tiny `check(condition, message)` function from `tests/TestRunner.h` instead of `assert`. It records a failure and keeps going, so one run reports every broken test, and it still works when `NDEBUG` turns `assert` off.
- `FakeDataSource` is a test double. It implements `IDataSource` with hard-coded quotes and counts how many times `loadHistory` is called. Passing it to `MarketDataService` proves the Strategy works, and the counter proves the history cache only loads once.
- The CSV tests write small files to `build/` and check splitting, the header and field-count errors with their line numbers, blank lines, empty files, number parsing, and that writing then reading gives back the same rows.
- The chart tests check the output size, a rise going bottom-left to top-right, a fall the other way, a flat series in the middle, a single value, stretching, sampling and the `|` connections.

## Likely questions and answers

Why does `find` return a pointer and not a reference?
A reference cannot be null, and an unknown symbol is a normal case, not an error. A null pointer says "not found" without an exception. The pointer does not own anything and points into the service's own vector.

Could that pointer dangle?
Yes, if `load()` ran again and replaced `quotes_`. That is why callers use it immediately and never store it. The app only loads once, at startup.

Why `unique_ptr<IDataSource>` and not a plain `CsvDataSource` member?
A plain member would fix the type at compile time. Owning it through a base-class pointer lets the service work with any data source, which is the point of the Strategy pattern.

Why does `history()` throw for an unknown symbol when `find()` returns null?
`history` returns a reference, and there is nothing valid to refer to. Throwing `out_of_range` is the only honest option, and the chart panel catches it.

What is the difference between `std::stod` throwing and your own check?
`stod` throws only if it cannot parse anything at the start. "12x" parses as 12 without an error, so the code compares how many characters were used with the field length.

Why write to a temporary file and rename?
Opening a file for writing empties it immediately. If the program died halfway, the data would be gone. Renaming over the old file is a single step, so the file is either fully old or fully new.

Why is `AsciiChart` a free function and not a class?
It has no state to keep between calls. A function from input to output is the simplest thing that works, and it is easy to test.
