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


def main(argv):
    if len(argv) < 4 or argv[1] not in ("quotes", "search"):
        raise RuntimeError("usage: fetch.py quotes OUTDIR SYM... | search OUTDIR QUERY")
    import yfinance as yf  # imported here so a missing package gives a clear error
    command, outdir = argv[1], argv[2]
    if command == "quotes":
        fetch_quotes(yf, outdir, [s.upper() for s in argv[3:]])
    else:
        search(yf, outdir, " ".join(argv[3:]))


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
