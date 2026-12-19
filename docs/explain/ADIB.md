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

## 8. Live data (`tools/fetch.py`, `Process`, `LiveDataSource`, `FallbackDataSource`)

Say: the C++ never talks to the network. A short Python script does the download with `yfinance`, writes tab-separated files into `cache/`, and the C++ reads them with the same `csv::readFile` as the sample data. Tabs, because company names like "Amazon.com, Inc." contain commas; `splitLine` and `readFile` now take the separator as a parameter.

`IDataSource` grew three methods: `fetchQuotes(symbols)` for fresh prices, `search(query)` for finding tickers by name, and `label()` for the status bar. `CsvDataSource` answers them from its files (its prices never change), and `LiveDataSource` runs the script.

`process::run` runs the script with `popen` and captures what it prints:

```cpp
std::unique_ptr<FILE, PipeCloser> pipe(popen(command.c_str(), "r"));
...
int status = pclose(pipe.release());
```

Say: a pipe from `popen` must be closed with `pclose`, so the `unique_ptr` gets a custom deleter that calls it. If reading throws, the destructor still closes the pipe (RAII). At the end I call `release()` and close it myself, because I need `pclose`'s return value to get the exit code.

Security: symbols and search text come from the user and end up in a shell command. Two defences:

1. `isValidSymbol` and `isValidQuery` allow only a small set of characters (letters, digits and a few like `.` `-` `^`). `quote aa;ls` is refused before anything runs. The symbol also becomes a file name under `cache/history/`, so `/` is not allowed either.
2. `shellQuote` wraps every argument in single quotes, so even an allowed character cannot start a new command.

If the script fails, it prints `error: ...` as its last line and exits with 1. `runScript` takes that line (`process::lastLine`) and throws `std::runtime_error("live data: ...")`, so the status bar shows the real reason, not yfinance's noise.

`FallbackDataSource` is the Decorator pattern: it is an `IDataSource` that wraps two others and owns both through `unique_ptr`. `loadQuotes()` tries the live one; if that throws (no internet, no Python, Yahoo blocking us), it remembers why and uses the sample source for the rest of the session. A later failure, like one refresh timing out, is shown as an error instead, so live and sample prices are never mixed. `active()` returns a raw, non-owning pointer to whichever is in use.

`MarketDataService` gained `refresh(symbols)`, `ensure(symbol)` and `lookup(query)`. `refresh` replaces an existing quote in place and pushes new ones on the end, and drops the cached history so the chart reloads. Because the vector can grow, a `Quote*` from `find()` must be used straight away and never stored. That is already how every caller uses it.

## 9. Research data for the function screens

The screens (DES, HP, CN, FA, ANR, MKT) need more than prices, so there is a second Strategy interface, `IResearchSource`, with `LiveResearchSource` (runs `fetch.py profile|bars|news|financials|analysts|indices|mostactive`) and `OfflineResearchSource` (every method throws "needs live data"). It is separate from `IDataSource` on purpose: interface segregation, so a price source does not have to know about news or financials.

The data types are in `core/Research.h`. Numbers Yahoo may not have are `std::optional`, so an ETF with no P/E is "missing", not 0.

`ResearchService` caches every answer in a `std::map` keyed by symbol. One function template does it for all seven caches:

```cpp
template <typename Value, typename Loader>
const Value& cached(std::map<std::string, Value>& cache, const std::string& key, Loader load);
```

Say: it looks the key up and calls `load()` only on a miss. `load()` runs before `emplace`, so if the fetch throws nothing is stored and the next request tries again. The returned references stay valid because `std::map` never moves its elements, until `clear()` on refresh.

`profile.tsv` is "field, value" rows instead of one wide row, so a field Yahoo lacks is just an empty value, and a field the C++ does not know is ignored. Volumes and market caps pass 2^31, so they are read as `double` and stored as `long long`, never `int`. A test pins a volume of 3,146,100,300.

`yfinance` is pinned to 1.9.0 in `tools/requirements.txt`, because older versions return the dividend yield as a fraction instead of a percent.

## 10. The tests (`test_csv.cpp`, `test_chart.cpp`, `test_live.cpp`, `test_research*.cpp`)

- We use a tiny `check(condition, message)` function from `tests/TestRunner.h` instead of `assert`. It records a failure and keeps going, so one run reports every broken test, and it still works when `NDEBUG` turns `assert` off.
- `FakeDataSource` is a test double. It implements `IDataSource` with hard-coded quotes and counts how many times `loadHistory` is called. Passing it to `MarketDataService` proves the Strategy works, and the counter proves the history cache only loads once.
- The CSV tests write small files to `build/` and check splitting, the header and field-count errors with their line numbers, blank lines, empty files, number parsing, and that writing then reading gives back the same rows.
- The research tests use `ResearchService` with a counting fake to check caching, that a failure is not cached, and the offline message. `test_research6.cpp` and `test_research7.cpp` run the parsers against `fake_research6.sh` and `fake_research7.sh`, including empty fields becoming `std::nullopt`, a bad number naming the file and line, and header-only files.
- The live tests never touch the network. `tests/fake_fetch.sh` takes the same arguments as `fetch.py` and writes canned files, and the test runs it with `sh` instead of Python. They check reading the files (including a name with a comma), the error line from a failed fetch, that bad symbols are refused before the script runs, that an argument like `x; echo injected` stays one argument, the fallback switching and its label, and that `refresh` replaces prices and drops the cached history.
- The chart tests check the output size, a rise going bottom-left to top-right, a fall the other way, a flat series in the middle, a single value, stretching, sampling and the `|` connections.

## Likely questions and answers

Why a Python script and not an HTTP library in C++?
Doing it in C++ needs libcurl and a JSON parser, two new libraries and a lot of code. The script is about 100 lines, and the C++ side reuses the CSV reader. It also keeps the network out of the C++, so the tests run without it.

How do you stop someone typing a shell command as a ticker?
Two layers: the symbol is checked against an allowed set of characters before anything runs, and every argument is single-quoted for the shell. A test checks that `x; echo injected` comes out as one argument.

What happens if Yahoo is down during the demo?
At startup, `FallbackDataSource` switches to the sample data and the status bar says why. We also run the main demo with `--offline`.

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
