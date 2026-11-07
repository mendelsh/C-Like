#!/bin/sh
# Runs every test. A test is either
#
#   tests/NAME.cl         one file, or
#   tests/NAME/main.cl    a folder, for tests with several files (main.cl
#                         imports the others)
#
# and has one or both of (next to the .cl file):
#
#   NAME.out / main.out   the program is compiled with clc and run, and
#                         what it prints must match this file
#   NAME.ast / main.ast   clc -ast output must match this file
#                         (lets us test syntax that can't be compiled yet)
#   NAME.types            clc -types output must match this file (the
#                         types depend on the platform: these files are
#                         for 64-bit Linux / macOS)
#
# Error tests: tests/errors/NAME.cl with tests/errors/NAME.err, the exact
# error output clc must give for it. A .cl file in tests/errors/ without
# a .err is a helper (a module the error tests import).
#
# Everything generated goes into build/tests/NAME/, so tests/ stays clean.
# Run from the project root (make test does that).

CLC=build/clc
WORK=build/tests
# platform facts cache for the tests (not ~/.cache/clc)
export CLC_CACHE=build/cache

rm -rf "$WORK"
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

# run_test NAME DIR BASE: the test's main file is DIR/BASE.cl, the
# expected files DIR/BASE.out and DIR/BASE.ast. All .cl files the test
# needs are already copied to $WORK/NAME/.
run_test() {
    name=$1
    dir=$2
    base=$3
    work="$WORK/$name"
    ok=1

    if [ ! -f "$dir/$base.out" ] && [ ! -f "$dir/$base.ast" ] &&
       [ ! -f "$dir/$base.types" ]; then
        echo "FAIL $name: needs $dir/$base.out, .ast or .types"
        fail=$((fail + 1))
        return
    fi

    if [ -f "$dir/$base.out" ]; then
        if "$CLC" "$work/$base.cl" > "$work/log" 2>&1; then
            "$work/$base" > "$work/actual" 2>&1
            check "$name" output "$dir/$base.out" "$work/actual" || ok=0
        else
            echo "FAIL $name: does not compile"
            sed 's/^/    /' "$work/log"
            ok=0
        fi
    fi

    if [ "$ok" -eq 1 ] && [ -f "$dir/$base.ast" ]; then
        # use the tests/ path, so the tree shows the same file name
        "$CLC" -ast "$dir/$base.cl" > "$work/ast" 2>&1
        check "$name" tree "$dir/$base.ast" "$work/ast" || ok=0
    fi

    if [ "$ok" -eq 1 ] && [ -f "$dir/$base.types" ]; then
        "$CLC" -types "$dir/$base.cl" > "$work/types" 2>&1
        check "$name" types "$dir/$base.types" "$work/types" || ok=0
    fi

    if [ "$ok" -eq 1 ]; then
        echo "ok   $name"
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
    fi
}

# one-file tests: tests/NAME.cl
for cl in tests/*.cl; do
    [ -e "$cl" ] || continue
    name=$(basename "$cl" .cl)
    mkdir -p "$WORK/$name"
    cp "$cl" "$WORK/$name/"
    run_test "$name" tests "$name"
done

# folder tests: tests/NAME/main.cl
for dir in tests/*/; do
    dir=${dir%/}
    [ -f "$dir/main.cl" ] || continue
    name=$(basename "$dir")
    mkdir -p "$WORK/$name"
    cp "$dir"/*.cl "$WORK/$name/"
    cp "$dir"/*.h "$WORK/$name/" 2>/dev/null       # C headers, if any
    run_test "$name" "$dir" main
done

# error tests: tests/errors/NAME.cl + NAME.err
for err in tests/errors/*.err; do
    [ -e "$err" ] || continue
    name=errors/$(basename "$err" .err)
    mkdir -p "$WORK/$name"
    # -print-c: no files are written and the C compiler is not run
    if "$CLC" -print-c "tests/$name.cl" > /dev/null 2> "$WORK/$name/stderr"; then
        echo "FAIL $name: compiled, but should give an error"
        fail=$((fail + 1))
    elif check "$name" "error message" "$err" "$WORK/$name/stderr"; then
        echo "ok   $name"
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
    fi
done

echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
