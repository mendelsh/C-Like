#!/bin/sh
# Runs every tests/NAME.cl:
#   1. compiles it with clc
#   2. runs the program
#   3. compares what it printed with tests/NAME.out
#
# Everything generated goes into build/tests/, so tests/ stays clean.
# Run from the project root (make test does that).

CLC=build/clc
WORK=build/tests

mkdir -p "$WORK"
pass=0
fail=0

for cl in tests/*.cl; do
    [ -e "$cl" ] || continue          # no .cl files at all
    name=$(basename "$cl" .cl)
    expected="tests/$name.out"

    cp "$cl" "$WORK/$name.cl"

    if ! "$CLC" "$WORK/$name.cl" > "$WORK/$name.log" 2>&1; then
        echo "FAIL $name: does not compile"
        sed 's/^/    /' "$WORK/$name.log"
        fail=$((fail + 1))
        continue
    fi

    "$WORK/$name" > "$WORK/$name.actual" 2>&1

    if [ ! -f "$expected" ]; then
        echo "FAIL $name: missing $expected"
        fail=$((fail + 1))
    elif diff -u "$expected" "$WORK/$name.actual" > "$WORK/$name.diff"; then
        echo "ok   $name"
        pass=$((pass + 1))
    else
        echo "FAIL $name: wrong output"
        sed 's/^/    /' "$WORK/$name.diff"
        fail=$((fail + 1))
    fi
done

echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
