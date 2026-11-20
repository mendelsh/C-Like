#!/bin/sh
# How fast is clc? Times one or two clc programs on the same work, many
# runs, and prints the median (and the fastest and slowest run).
#
#   sh tests/speed.sh MODE CLC [OTHER_CLC] [RUNS]
#
# MODE is what clc is asked to do:
#   tokens   clc -tokens   (the lexer)
#   parse    clc -parse    (lexer + parser, the file alone)
#   ast      clc -ast      (the file with its imports, then the parser)
#   names    clc -names    (the same, and every file's names printed)
#   rewrites clc -rewrites (loading with every rewrite, all printed)
#   c        clc -print-c  (everything)
#
# The work, each run:
#   files  every .c-l file of tests/, std/, clc/ and cl/, one clc each
#          (start-up included: what using clc feels like)
#   big    one file made of the old clc's sources (17000 lines: how fast clc
#          goes through a lot of code; not for c)
#
# Run it from the project root, on a computer that is plugged in and not
# busy (on battery the CPU is slower, and all numbers with it).

MODE=${1:-tokens}
A=${2:-build/clc}
B=${3:-}
RUNS=${4:-15}
WORK=build/speed
mkdir -p "$WORK"

case "$MODE" in
tokens) FLAG=-tokens ;;
parse)  FLAG=-parse ;;
ast)    FLAG=-ast ;;
names)  FLAG=-names ;;
rewrites) FLAG=-rewrites ;;
c)      FLAG=-print-c ;;
*) echo "speed.sh: MODE is tokens, parse, ast, names, rewrites or c" >&2; exit 2 ;;
esac

FILES=$(find tests std clc cl -name '*.c-l' -not -path 'tests/errors/*' | sort)
BIG="$WORK/big.c-l"
if [ ! -f "$BIG" ]; then
    : > "$BIG"
    for f in old/src/*.c-l; do
        grep -v '^#include "' "$f" >> "$BIG"
    done
fi

now_ns() { date +%s%N; }

# time_once CLC WHAT: nanoseconds for one run of WHAT (files or big). Each
# clc gets its own cache folder: two versions of clc may write their cache
# files in different ways, and must not keep replacing each other's.
time_once() {
    cache="$WORK/cache-$(echo "$1" | tr '/.' '__')"
    start=$(now_ns)
    if [ "$2" = files ]; then
        for f in $FILES; do
            CLC_CACHE="$cache" CLC_HOME=. "$1" $FLAG "$f" > /dev/null 2>&1
        done
    else
        CLC_CACHE="$cache" CLC_HOME=. "$1" $FLAG "$BIG" > /dev/null 2>&1
    fi
    end=$(now_ns)
    echo $((end - start))
}

# stats CLC WHAT: "median min max" in ms over RUNS runs
stats() {
    i=0
    : > "$WORK/times"
    while [ $i -lt "$RUNS" ]; do
        time_once "$1" "$2" >> "$WORK/times"
        i=$((i + 1))
    done
    sort -n "$WORK/times" | awk '{ t[NR] = $1 } END {
        m = NR % 2 ? t[(NR + 1) / 2] : (t[NR / 2] + t[NR / 2 + 1]) / 2;
        printf "%9.1f %9.1f %9.1f", m / 1e6, t[1] / 1e6, t[NR] / 1e6 }'
}

WHATS=files
[ "$MODE" != c ] && WHATS="files big"
echo "clc $FLAG, $RUNS runs, ms:      median      fastest   slowest"
for what in $WHATS; do
    printf "%-6s %-22s %s\n" "$what" "$A" "$(stats "$A" $what)"
    if [ -n "$B" ]; then
        printf "%-6s %-22s %s\n" "$what" "$B" "$(stats "$B" $what)"
    fi
done
