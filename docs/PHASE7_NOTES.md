<!-- Owner: Raby Meelar (screens) and Adib Rouf (data and tests) -->
# Phase 7 notes: FA, ANR, MKT

## How to use

Start the app normally (`./build/terminal_lite`, live mode). The screens need
live data; with `--offline` each one says so in the status bar.

| Type | Shows |
|---|---|
| `fa AAPL` or `AAPL FA` | Revenue, net income and diluted EPS for the last four fiscal years, newest first, then the latest year's revenue growth and net margin |
| `anr AAPL` or `AAPL ANR` | This month's analyst ratings (strong buy to strong sell) as text bars, the consensus, and the mean, high and low price targets with the upside from the current price |
| `mkt` | S&P 500, Dow Jones, Nasdaq, Russell 2000 and VIX with last, change and percent change, then today's 15 most active US stocks |

Keys on a screen: `j`/`k` (or the arrow keys) move through the MKT list when it
is longer than the panel, `r` refreshes (fetches again), `Esc` closes the
screen, `u` undoes opening it.

If Yahoo has no data (for example `fa SPY`, an ETF with no income statement),
the status bar shows the reason and the view stays as it was.

Below 100 terminal columns the screens drop to a compact layout: MKT leaves out
the change column and FA heads the net income column "Profit".

## File formats

fetch.py writes tab-separated files, one header line, and leaves a number empty
when Yahoo does not have it. The C++ parser turns an empty field into
`std::nullopt`, so a missing number is never shown as 0.

`cache/research/<SYM>/financials.tsv`, from `Ticker.income_stmt` (annual).
At most four rows, newest first. Yahoo pads the oldest year with an empty
column; rows with no numbers at all are skipped.

    year  revenue  net_income  eps
    2026  478834000000  132175000000  8.98

`cache/research/<SYM>/analysts.tsv`, one row. Counts come from
`Ticker.recommendations` (row 0, period "0m", the current month). The
recommendation key, targets and current price come from `Ticker.info`
(`recommendationKey`, `targetMeanPrice`, `targetHighPrice`, `targetLowPrice`,
`currentPrice`). Two Yahoo calls in all.

    symbol  strong_buy  buy  hold  sell  strong_sell  recommendation  target_mean  target_high  target_low  current
    AAPL    6           20   12    3     3            buy             350.3321     425          250         337.76

`cache/research/market/indices.tsv`, from one `yf.download` of
`^GSPC ^DJI ^IXIC ^RUT ^VIX` over 5 days. The last two daily closes give the
price and previous close. Same columns as `quotes.tsv`.

    symbol  name     last       prev_close
    ^GSPC   S&P 500  7301.3301  7196.6001

`cache/research/market/mostactive.tsv`, from `yf.screen("most_actives", count=15)`,
Yahoo's predefined screener, busiest first. Same columns.

    symbol  name                last    prev_close
    NVDA    NVIDIA Corporation  141.22  137.77

## Design points worth explaining in the exam

- Snapshot by value. Each screen's `load()` copies what ResearchService returns
  into its own members. `render()` draws only that copy, so it never fetches,
  never throws, and a refresh (which calls `ResearchService::clear()`) cannot
  leave the screen holding a dangling reference into the old cache.
- Strong exception guarantee in `load()`. The data is fetched into local
  variables first and only then moved into the members. If the fetch throws,
  the screen is unchanged and Workspace keeps showing what it showed before.
- MKT treats the indices as required and the most active list as optional:
  if only the screener fails, the screen still opens and says why the list is
  missing.
- Phase 7 parser helpers live in `namespace { namespace phase7 { ... } }` in
  LiveResearchSource.cpp: private to that file, and named so they cannot clash
  with the phase 6 helpers in the same file.
- ANR falls back to the price MarketDataService already has when Yahoo leaves
  out `currentPrice`. That is the only use of the market service in phase 7.
- `yframe` instead of `frame` on every screen: the content scrolls up and down
  only, so rows shrink to the panel width at 70 columns instead of being cut off
  on the right.

## Tests

`tests/test_research7.cpp` drives LiveResearchSource with
`tests/fake_research7.sh`, a shell script with the same arguments as fetch.py
that writes canned files. No network or Python is needed. It covers a normal
parse for each file, empty fields becoming `std::nullopt`, a bad number naming
the file and line, a failed fetch showing the script's error line, and an
invalid symbol being refused before anything runs.
