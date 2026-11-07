#!/bin/sh
# Runs every tests/NAME.cl:
#   1. compiles it with clc
#   2. runs the program
#   3. compares what it printed with tests/NAME.out
#   4. if tests/NAME.ast exists: compares clc -ast output with it
#
# Everything generated goes into build/tests/, so tests/ stays clean.
# Run from the project root (make test does that).

CLC=build/clc
WORK=build/tests

mkdir -p "$WORK"
pass=0
fail=0

# check NAME WHAT EXPECTED ACTUAL: compares two files, prints the diff.
# Returns 0 if they are the same.
check() {
    if diff -u "$3" "$4" > "$WORK/$1.diff"; then
        return 0
    fi
    echo "FAIL $1: wrong $2"
    sed 's/^/    /' "$WORK/$1.diff"
    return 1
}

for cl in tests/*.cl; do
    [ -e "$cl" ] || continue          # no .cl files at all
    name=$(basename "$cl" .cl)

    cp "$cl" "$WORK/$name.cl"

    if ! "$CLC" "$WORK/$name.cl" > "$WORK/$name.log" 2>&1; then
        echo "FAIL $name: does not compile"
        sed 's/^/    /' "$WORK/$name.log"
        fail=$((fail + 1))
        continue
    fi

    if [ ! -f "tests/$name.out" ]; then
        echo "FAIL $name: missing tests/$name.out"
        fail=$((fail + 1))
        continue
    fi

    "$WORK/$name" > "$WORK/$name.actual" 2>&1
    ok=1
    check "$name" output "tests/$name.out" "$WORK/$name.actual" || ok=0

    if [ -f "tests/$name.ast" ]; then
        # use the tests/ path, so the tree shows the same file name
        "$CLC" -ast "$cl" > "$WORK/$name.ast" 2>&1
        check "$name" tree "tests/$name.ast" "$WORK/$name.ast" || ok=0
    fi

    if [ "$ok" -eq 1 ]; then
        echo "ok   $name"
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
    fi
done

echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
