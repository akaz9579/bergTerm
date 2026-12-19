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

def profile(yf, outdir, symbol):
    raise RuntimeError("DES is not built yet (phase 6)")


def bars(yf, outdir, symbol):
    raise RuntimeError("HP is not built yet (phase 6)")


def news(yf, outdir, symbol):
    raise RuntimeError("CN is not built yet (phase 6)")


# ---- Phase 7: FA, ANR, MKT -------------------------------------------------

def financials(yf, outdir, symbol):
    raise RuntimeError("FA is not built yet (phase 7)")


def analysts(yf, outdir, symbol):
    raise RuntimeError("ANR is not built yet (phase 7)")


def indices(yf, outdir, symbol):
    raise RuntimeError("MKT is not built yet (phase 7)")


def mostactive(yf, outdir, symbol):
    raise RuntimeError("MKT is not built yet (phase 7)")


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
