# Owner: Adib Rouf
# Stands in for tools/fetch.py's phase 6 commands in the tests: same arguments,
# same files, canned data, no network. Symbol "FAIL" fails like an unknown one.
#   sh tests/fake_research6.sh profile|bars|news OUTDIR SYM
command="$1"
outdir="$2"
symbol="$3"
dir="$outdir/research/$symbol"
mkdir -p "$dir"
if [ "$symbol" = "FAIL" ]; then
    echo "error: no profile for FAIL" >&2
    exit 1
fi
if [ "$symbol" = "EMPTY" ]; then
    printf 'date\ttitle\tpublisher\tlink\n' > "$dir/news.tsv"
    printf 'date\topen\thigh\tlow\tclose\tvolume\n' > "$dir/bars.tsv"
    exit 0
fi
if [ "$symbol" = "BADNUM" ]; then
    printf 'field\tvalue\nname\tBad Co\nmarket_cap\tlots\n' > "$dir/profile.tsv"
    exit 0
fi
case "$command" in
profile)
    {
        printf 'field\tvalue\n'
        printf 'name\tAlpha, Inc.\n'
        printf 'sector\tTechnology\n'
        printf 'summary\tMakes things, sells them.\n'
        printf 'market_cap\t4908390023168\n'
        printf 'pe\t\n'
        printf 'dividend_yield\t0.33\n'
        printf 'employees\t167000\n'
        printf 'some_new_field\tignored\n'
    } > "$dir/profile.tsv"
    ;;
bars)
    {
        printf 'date\topen\thigh\tlow\tclose\tvolume\n'
        printf '2026-12-18\t331.72\t338.8\t326.33\t337.76\t3146100300\n'
        printf '2026-12-17\t326.05\t329.9\t324.96\t328.73\t62630900\n'
    } > "$dir/bars.tsv"
    ;;
news)
    {
        printf 'date\ttitle\tpublisher\tlink\n'
        printf '2026-12-19\tAlpha, Beta and you\tWire\thttps://example.org/a\n'
        printf '2026-12-18\tNo link story\tPaper\t\n'
    } > "$dir/news.tsv"
    ;;
*)
    echo "error: unknown command $command" >&2
    exit 1
    ;;
esac
