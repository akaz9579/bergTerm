# Owner: Adib Rouf
# Fetches live market data with yfinance and writes it as tab-separated files
# that the C++ app reads (LiveDataSource). The app runs this script; nothing
# else talks to the network.
#
#   python3 tools/fetch.py quotes OUTDIR SYM [SYM ...]
#       OUTDIR/quotes.tsv        symbol, name, last, prev_close
#       OUTDIR/history/SYM.tsv   date, close (one year of daily closes)
#   python3 tools/fetch.py search OUTDIR QUERY
#       OUTDIR/search.tsv        symbol, name, exchange
#
# Function screens (each writes OUTDIR/research/<SYMBOL>/<command>.tsv, or
# OUTDIR/research/market/<command>.tsv for the market-wide ones):
#   phase 6: profile SYM, bars SYM, news SYM
#   phase 7: financials SYM, analysts SYM, indices, mostactive
#
# Tabs, not commas, because company names and headlines contain commas.
# On failure it prints "error: ..." as its last line and exits with 1.

import os
import sys
import threading

TIME_LIMIT_SECONDS = 30


def clean(text):
    """Makes a value safe for one tab-separated field."""
    text = str(text) if text is not None else ""
    for ch in "\t\r\n":
        text = text.replace(ch, " ")
    return text.strip()


def number(value):
    """Prints a price without float noise such as 198.74000000000001."""
    return f"{float(value):.4f}".rstrip("0").rstrip(".")


def write_tsv(path, header, rows):
    """Writes a temporary file and renames it, so the app never reads half a file."""
    os.makedirs(os.path.dirname(path), exist_ok=True)
    tmp = path + ".tmp"
    with open(tmp, "w", encoding="utf-8") as f:
        f.write("\t".join(header) + "\n")
        for row in rows:
            f.write("\t".join(clean(v) for v in row) + "\n")
    os.replace(tmp, path)


def read_names(path):
    names = {}
    if os.path.exists(path):
        with open(path, encoding="utf-8") as f:
            next(f, None)
            for line in f:
                parts = line.rstrip("\n").split("\t")
                if len(parts) == 2 and parts[1]:
                    names[parts[0]] = parts[1]
    return names


def company_name(yf, symbol, names):
    """Looks a name up once and remembers it; .info is slow and rate limited."""
    if symbol in names:
        return names[symbol]
    try:
        info = yf.Ticker(symbol).info
        name = info.get("shortName") or info.get("longName")
    except Exception:
        name = None
    if name:
        names[symbol] = clean(name)
        return names[symbol]
    return symbol


def fetch_quotes(yf, outdir, symbols):
    frame = yf.download(symbols, period="1y", interval="1d", group_by="ticker",
                        auto_adjust=False, progress=False, timeout=10)
    names_path = os.path.join(outdir, "names.tsv")
    names = read_names(names_path)
    quotes = []
    for symbol in symbols:
        try:
            closes = frame[symbol]["Close"].dropna()
        except KeyError:
            continue
        if closes.empty:
            continue
        history = [(day.strftime("%Y-%m-%d"), number(close)) for day, close in closes.items()]
        write_tsv(os.path.join(outdir, "history", symbol + ".tsv"), ["date", "close"], history)
        last = closes.iloc[-1]
        prev = closes.iloc[-2] if len(closes) > 1 else last
        quotes.append((symbol, company_name(yf, symbol, names), number(last), number(prev)))
    if not quotes:
        raise RuntimeError("no data for " + " ".join(symbols) +
                           " (unknown symbol, or Yahoo Finance is unreachable)")
    write_tsv(os.path.join(outdir, "quotes.tsv"), ["symbol", "name", "last", "prev_close"], quotes)
    write_tsv(names_path, ["symbol", "name"], sorted(names.items()))


def search(yf, outdir, query):
    results = yf.Search(query, max_results=10).quotes
    rows = []
    for q in results:
        if q.get("quoteType") not in ("EQUITY", "ETF", "INDEX"):
            continue  # skip futures and options, which the app cannot chart
        rows.append((q.get("symbol"), q.get("shortname") or q.get("longname") or "",
                     q.get("exchDisp") or q.get("exchange") or ""))
    write_tsv(os.path.join(outdir, "search.tsv"), ["symbol", "name", "exchange"], rows)


def research_path(outdir, symbol, command):
    """Where a function screen's file goes: research/<SYMBOL>/ or research/market/."""
    folder = symbol.upper() if symbol else "market"
    return os.path.join(outdir, "research", folder, command + ".tsv")


# ---- Phase 6: DES, HP, CN --------------------------------------------------

def optional_number(value):
    """A number field, or "" when Yahoo has no value (the C++ reads "" as missing)."""
    try:
        if value is None or value != value:  # value != value is true only for NaN
            return ""
        return number(value)
    except (TypeError, ValueError):
        return ""


def profile(yf, outdir, symbol):
    """DES. profile.tsv has one "field<TAB>value" row per field, so a field
    Yahoo lacks is just an empty value. Fields: name, sector, industry, country,
    website, summary, market_cap, pe, forward_pe, dividend_yield, beta,
    high_52w, low_52w, employees. yfinance 1.9 gives dividendYield already in
    percent (0.33 means 0.33%); older versions gave a fraction, hence the pin
    in tools/requirements.txt."""
    info = yf.Ticker(symbol).info
    name = info.get("longName") or info.get("shortName")
    if not name:
        raise RuntimeError("no profile for " + symbol)
    try:
        employees = str(int(info.get("fullTimeEmployees"))) if info.get("fullTimeEmployees") else ""
    except (TypeError, ValueError):
        employees = ""
    rows = [
        ("name", name),
        ("sector", info.get("sector") or ""),
        ("industry", info.get("industry") or ""),
        ("country", info.get("country") or ""),
        ("website", info.get("website") or ""),
        ("summary", info.get("longBusinessSummary") or ""),
        ("market_cap", optional_number(info.get("marketCap"))),
        ("pe", optional_number(info.get("trailingPE"))),
        ("forward_pe", optional_number(info.get("forwardPE"))),
        ("dividend_yield", optional_number(info.get("dividendYield"))),
        ("beta", optional_number(info.get("beta"))),
        ("high_52w", optional_number(info.get("fiftyTwoWeekHigh"))),
        ("low_52w", optional_number(info.get("fiftyTwoWeekLow"))),
        ("employees", employees),
    ]
    write_tsv(research_path(outdir, symbol, "profile"), ["field", "value"], rows)


def bars(yf, outdir, symbol):
    """HP. bars.tsv: date, open, high, low, close, volume for six months, newest first."""
    frame = yf.Ticker(symbol).history(period="6mo", interval="1d", auto_adjust=False)
    frame = frame.dropna(subset=["Open", "High", "Low", "Close"])
    if frame.empty:
        raise RuntimeError("no price history for " + symbol)
    rows = []
    for day, bar in frame.iloc[::-1].iterrows():
        try:
            volume = str(int(bar["Volume"]))
        except (TypeError, ValueError, OverflowError):  # NaN or infinite volume
            volume = "0"
        rows.append((day.strftime("%Y-%m-%d"), number(bar["Open"]), number(bar["High"]),
                     number(bar["Low"]), number(bar["Close"]), volume))
    write_tsv(research_path(outdir, symbol, "bars"),
              ["date", "open", "high", "low", "close", "volume"], rows)


def news(yf, outdir, symbol):
    """CN. news.tsv: date, title, publisher, link, newest first. An empty list
    is not an error: some securities simply have no recent stories."""
    rows = []
    def field(parent, key):
        """parent[key]["url"]-style lookups that tolerate missing or non-dict values."""
        value = parent.get(key) if isinstance(parent, dict) else None
        return value if isinstance(value, dict) else {}

    for item in yf.Ticker(symbol).news or []:
        if not isinstance(item, dict):
            continue
        story = item.get("content") or item  # yfinance 1.x nests the story under "content"
        if not isinstance(story, dict) or not story.get("title"):
            continue
        date = str(story.get("pubDate") or story.get("displayTime") or "")[:10]
        publisher = field(story, "provider").get("displayName") or story.get("publisher") or ""
        link = (field(story, "canonicalUrl").get("url") or field(story, "clickThroughUrl").get("url")
                or story.get("link") or "")
        rows.append((date, story["title"], publisher, link))
    rows.sort(key=lambda row: row[0], reverse=True)
    write_tsv(research_path(outdir, symbol, "news"), ["date", "title", "publisher", "link"], rows)


# ---- Phase 7: FA, ANR, MKT -------------------------------------------------

def financials(yf, outdir, symbol):
    """FA. research/<SYM>/financials.tsv: year, revenue, net_income, eps.
    One row per fiscal year from the annual income statement, newest first, at
    most four. eps is diluted EPS. A number Yahoo does not have is left empty."""
    statement = yf.Ticker(symbol).income_stmt
    if statement is None or statement.empty:
        raise RuntimeError("no financial statements for " + symbol)

    def value(row_name, column):
        if row_name in statement.index:
            return optional_number(statement.loc[row_name, column])
        return ""

    rows = []
    for column in statement.columns:  # Yahoo lists the newest year first
        row = (str(getattr(column, "year", str(column)[:4])), value("Total Revenue", column),
               value("Net Income", column), value("Diluted EPS", column))
        if any(row[1:]):  # Yahoo pads the oldest year with an empty column; skip it
            rows.append(row)
    if not rows:
        raise RuntimeError("no financial statements for " + symbol)
    write_tsv(research_path(outdir, symbol, "financials"),
              ["year", "revenue", "net_income", "eps"], rows[:4])


def analysts(yf, outdir, symbol):
    """ANR. research/<SYM>/analysts.tsv: one row with symbol, strong_buy, buy,
    hold, sell, strong_sell, recommendation, target_mean, target_high,
    target_low, current. The counts are this month's ("0m") ratings; the
    targets, the recommendation key (for example "buy") and the current price
    come from .info. Two calls in all, because Yahoo rate-limits."""
    ticker = yf.Ticker(symbol)
    counts = {"strongBuy": 0, "buy": 0, "hold": 0, "sell": 0, "strongSell": 0}
    ratings = ticker.recommendations
    if ratings is not None and not ratings.empty:
        latest = ratings.iloc[0]  # row 0 is period "0m", the current month
        for key in counts:
            if key in latest and latest[key] == latest[key]:
                counts[key] = int(latest[key])
    info = ticker.info or {}
    targets = [optional_number(info.get(k)) for k in
               ("targetMeanPrice", "targetHighPrice", "targetLowPrice")]
    if sum(counts.values()) == 0 and not any(targets):
        raise RuntimeError("no analyst coverage for " + symbol)
    current = info.get("currentPrice") or info.get("regularMarketPrice")
    # Yahoo writes "none" when no analyst covers the stock; the panel shows "n/a" for "".
    recommendation = str(info.get("recommendationKey") or "")
    if recommendation.lower() == "none":
        recommendation = ""
    row = [symbol] + [str(counts[k]) for k in counts] + \
          [recommendation] + targets + [optional_number(current)]
    write_tsv(research_path(outdir, symbol, "analysts"),
              ["symbol", "strong_buy", "buy", "hold", "sell", "strong_sell", "recommendation",
               "target_mean", "target_high", "target_low", "current"], [row])


# The indices MKT shows, in display order, with the names people know them by.
INDICES = [("^GSPC", "S&P 500"), ("^DJI", "Dow Jones"), ("^IXIC", "Nasdaq"),
           ("^RUT", "Russell 2000"), ("^VIX", "VIX volatility")]


def indices(yf, outdir, symbol):
    """MKT. research/market/indices.tsv: symbol, name, last, prev_close, the same
    columns as quotes.tsv. One download for all five; the last two daily closes
    give the price and the previous close."""
    symbols = [s for s, _ in INDICES]
    frame = yf.download(symbols, period="5d", interval="1d", group_by="ticker",
                        auto_adjust=False, progress=False, timeout=10)
    rows = []
    for s, name in INDICES:
        try:
            closes = frame[s]["Close"].dropna()
        except KeyError:
            continue
        if closes.empty:
            continue
        last = closes.iloc[-1]
        prev = closes.iloc[-2] if len(closes) > 1 else last
        rows.append((s, name, number(last), number(prev)))
    if not rows:
        raise RuntimeError("no index data (Yahoo Finance is unreachable)")
    write_tsv(research_path(outdir, "", "indices"), ["symbol", "name", "last", "prev_close"], rows)


def mostactive(yf, outdir, symbol):
    """MKT. research/market/mostactive.tsv: symbol, name, last, prev_close for
    today's 15 most traded US stocks, busiest first, from Yahoo's predefined
    "most_actives" screener (one call)."""
    result = yf.screen("most_actives", count=15) or {}
    rows = []
    for q in result.get("quotes", []):
        last = optional_number(q.get("regularMarketPrice"))
        # optional_number returns text, so "0" would pass a plain truth test.
        if not q.get("symbol") or not last or float(last) == 0:
            continue
        prev = optional_number(q.get("regularMarketPreviousClose"))
        if not prev or float(prev) == 0:
            prev = last
        rows.append((q["symbol"], q.get("shortName") or q.get("longName") or q["symbol"], last, prev))
    if not rows:
        raise RuntimeError("no most active list (Yahoo Finance is unreachable)")
    write_tsv(research_path(outdir, "", "mostactive"), ["symbol", "name", "last", "prev_close"], rows)


# command -> (function, needs a symbol)
RESEARCH = {
    "profile": (profile, True),
    "bars": (bars, True),
    "news": (news, True),
    "financials": (financials, True),
    "analysts": (analysts, True),
    "indices": (indices, False),
    "mostactive": (mostactive, False),
}


def main(argv):
    commands = ("quotes", "search") + tuple(RESEARCH)
    if len(argv) < 3 or argv[1] not in commands:
        raise RuntimeError("usage: fetch.py quotes OUTDIR SYM... | search OUTDIR QUERY | "
                           "<research command> OUTDIR [SYM]")
    import yfinance as yf  # imported here so a missing package gives a clear error
    command, outdir = argv[1], argv[2]
    if command == "quotes" and len(argv) >= 4:
        fetch_quotes(yf, outdir, [s.upper() for s in argv[3:]])
    elif command == "search" and len(argv) >= 4:
        search(yf, outdir, " ".join(argv[3:]))
    elif command in RESEARCH:
        function, needs_symbol = RESEARCH[command]
        if needs_symbol and len(argv) != 4:
            raise RuntimeError(command + " needs one symbol")
        function(yf, outdir, argv[3].upper() if needs_symbol else "")
    else:
        raise RuntimeError(command + " needs more arguments")


def give_up():
    """Runs on a timer thread, so it fires even while the main thread waits on the network."""
    print(f"error: Yahoo Finance did not answer within {TIME_LIMIT_SECONDS} seconds", file=sys.stderr)
    sys.stderr.flush()
    os._exit(1)


if __name__ == "__main__":
    # The app waits for this script, so it must never hang: give up after a fixed time.
    watchdog = threading.Timer(TIME_LIMIT_SECONDS, give_up)
    watchdog.daemon = True
    watchdog.start()
    try:
        main(sys.argv)
    except Exception as e:  # one clear line for the app's status bar
        print("error: " + clean(e), file=sys.stderr)
        sys.exit(1)
