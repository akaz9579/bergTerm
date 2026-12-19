# Owner: Adib Rouf
# Stands in for tools/fetch.py in the tests: same arguments, same output files,
# canned data, no network and no Python. "FAIL" fails like an unknown symbol.
#   sh tests/fake_fetch.sh quotes OUTDIR SYM...
#   sh tests/fake_fetch.sh search OUTDIR QUERY
command="$1"
outdir="$2"
shift 2
mkdir -p "$outdir/history"

if [ "$command" = "search" ]; then
    printf 'symbol\tname\texchange\n' > "$outdir/search.tsv"
    printf 'AAA\tAlpha, Inc.\tNASDAQ\n' >> "$outdir/search.tsv"
    printf 'AAB\tAlpha Beta Corp\tNYSE\n' >> "$outdir/search.tsv"
    exit 0
fi

printf 'symbol\tname\tlast\tprev_close\n' > "$outdir/quotes.tsv"
found=0
for symbol in "$@"; do
    if [ "$symbol" = "FAIL" ]; then
        continue
    fi
    found=1
    printf '%s\t%s, Inc.\t110.5\t100\n' "$symbol" "$symbol" >> "$outdir/quotes.tsv"
    printf 'date\tclose\n2026-12-17\t100\n2026-12-18\t110.5\n' > "$outdir/history/$symbol.tsv"
done
if [ "$found" = "0" ]; then
    echo "some library noise on stderr" >&2
    echo "error: no data for $*" >&2
    exit 1
fi
