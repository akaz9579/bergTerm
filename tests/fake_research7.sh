# Owner: Adib Rouf
# Stands in for tools/fetch.py in the phase 7 tests: same arguments, same output
# files, canned data, no network and no Python.
#   sh tests/fake_research7.sh financials OUTDIR SYM
#   sh tests/fake_research7.sh analysts OUTDIR SYM
#   sh tests/fake_research7.sh indices OUTDIR
#   sh tests/fake_research7.sh mostactive OUTDIR
# Symbol FAIL fails like an unknown symbol. Symbol GAPS leaves numbers empty,
# the way Yahoo does when it has no figure. Symbol JUNK writes a bad number,
# EMPTY writes no financial years and TWO writes two analyst rows.
command="$1"
outdir="$2"
symbol="$3"

if [ "$symbol" = "FAIL" ]; then
    echo "some library noise on stderr" >&2
    echo "error: no data for FAIL" >&2
    exit 1
fi

if [ -n "$symbol" ]; then
    dir="$outdir/research/$symbol"
else
    dir="$outdir/research/market"
fi
mkdir -p "$dir"

case "$command" in
financials)
    file="$dir/financials.tsv"
    printf 'year\trevenue\tnet_income\teps\n' > "$file"
    if [ "$symbol" = "GAPS" ]; then
        printf '2026\t1000\t\t\n' >> "$file"
    elif [ "$symbol" = "JUNK" ]; then
        printf '2026\tlots\t1\t1\n' >> "$file"
    elif [ "$symbol" = "EMPTY" ]; then
        :  # header only, as if Yahoo returned no statements
    else
        printf '2026\t478834000000\t132175000000\t8.98\n' >> "$file"
        printf '2025\t416161000000\t112010000000\t7.46\n' >> "$file"
    fi
    ;;
analysts)
    file="$dir/analysts.tsv"
    printf 'symbol\tstrong_buy\tbuy\thold\tsell\tstrong_sell\trecommendation\ttarget_mean\ttarget_high\ttarget_low\tcurrent\n' > "$file"
    if [ "$symbol" = "GAPS" ]; then
        printf 'GAPS\t0\t1\t0\t0\t0\t\t\t\t\t\n' >> "$file"
    elif [ "$symbol" = "TWO" ]; then
        printf 'TWO\t1\t1\t1\t1\t1\tbuy\t1\t1\t1\t1\n' >> "$file"
        printf 'TWO\t1\t1\t1\t1\t1\tbuy\t1\t1\t1\t1\n' >> "$file"
    elif [ "$symbol" = "JUNK" ]; then
        printf 'JUNK\tmany\t1\t1\t1\t1\tbuy\t1\t1\t1\t1\n' >> "$file"
    else
        printf '%s\t6\t20\t12\t3\t3\tbuy\t350.33\t425\t250\t337.76\n' "$symbol" >> "$file"
    fi
    ;;
indices)
    printf 'symbol\tname\tlast\tprev_close\n' > "$dir/indices.tsv"
    printf '^GSPC\tS&P 500\t7301.33\t7196.6\n' >> "$dir/indices.tsv"
    printf '^VIX\tVIX volatility\t17.39\t20.38\n' >> "$dir/indices.tsv"
    ;;
mostactive)
    printf 'symbol\tname\tlast\tprev_close\n' > "$dir/mostactive.tsv"
    printf 'NVDA\tNVIDIA Corporation\t141.22\t137.77\n' >> "$dir/mostactive.tsv"
    printf 'T\tAT&T Inc.\t23.62\t22.76\n' >> "$dir/mostactive.tsv"
    printf 'INTC\tIntel Corporation\t58.8\t58.59\n' >> "$dir/mostactive.tsv"
    ;;
*)
    echo "error: unknown command $command" >&2
    exit 1
    ;;
esac
