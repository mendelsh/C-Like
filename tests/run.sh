#!/bin/sh
# Runs every test. A test is either
#
#   tests/NAME.c-l         one file, or
#   tests/NAME/main.c-l    a folder, for tests with several files (main.c-l
#                         imports the others)
#
# and has one or both of (next to the .c-l file):
#
#   NAME.out / main.out   the program is compiled with clc and run, and
#                         what it prints must match this file
#   NAME.ast / main.ast   clc -ast output must match this file
#                         (lets us test syntax that can't be compiled yet)
#   NAME.types            clc -types output must match this file (the
#                         types depend on the platform: these files are
#                         for 64-bit Linux / macOS)
#   NAME.h                clc -print-h output must match this file (for a
#                         module)
#   NAME.decls            clc -decls output must match this file (the
#                         declarations as type trees, in words)
#
# C project tests: tests/NAME/main.c is plain C that uses c-like modules
# (NAME/x.c-l, or a folder NAME/x/). Each module gets x.c and x.h from
# clc -emit-c / -emit-h, then cc builds main.c with them and the program's
# output must match main.out.
#
# Error tests: tests/errors/NAME.c-l with tests/errors/NAME.err, the exact
# error output clc must give for it. A .c-l file in tests/errors/ without
# a .err is a helper (a module the error tests import).
#
# Everything generated goes into build/tests/NAME/, so tests/ stays clean.
# Run from the project root (make test does that).

CLC=${CLC:-build/clc}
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

# run_test NAME DIR BASE: the test's main file is DIR/BASE.c-l, the
# expected files DIR/BASE.out and DIR/BASE.ast. All .c-l files the test
# needs are already copied to $WORK/NAME/.
run_test() {
    name=$1
    dir=$2
    base=$3
    work="$WORK/$name"
    ok=1

    if [ ! -f "$dir/$base.out" ] && [ ! -f "$dir/$base.ast" ] &&
       [ ! -f "$dir/$base.types" ] && [ ! -f "$dir/$base.h" ] &&
       [ ! -f "$dir/$base.decls" ]; then
        echo "FAIL $name: needs $dir/$base.out, .ast, .types, .h or .decls"
        fail=$((fail + 1))
        return
    fi

    if [ -f "$dir/$base.out" ]; then
        if "$CLC" "$work/$base.c-l" > "$work/log" 2>&1; then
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
        "$CLC" -ast "$dir/$base.c-l" > "$work/ast" 2>&1
        check "$name" tree "$dir/$base.ast" "$work/ast" || ok=0
    fi

    if [ "$ok" -eq 1 ] && [ -f "$dir/$base.types" ]; then
        "$CLC" -types "$dir/$base.c-l" > "$work/types" 2>&1
        check "$name" types "$dir/$base.types" "$work/types" || ok=0
    fi

    if [ "$ok" -eq 1 ] && [ -f "$dir/$base.h" ]; then
        "$CLC" -print-h "$dir/$base.c-l" > "$work/h" 2>&1
        check "$name" ".h" "$dir/$base.h" "$work/h" || ok=0
    fi

    if [ "$ok" -eq 1 ] && [ -f "$dir/$base.decls" ]; then
        "$CLC" -decls "$dir/$base.c-l" > "$work/decls" 2>&1
        check "$name" "type trees" "$dir/$base.decls" "$work/decls" || ok=0
    fi

    if [ "$ok" -eq 1 ]; then
        echo "ok   $name"
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
    fi
}

# one-file tests: tests/NAME.c-l
for cl in tests/*.c-l; do
    [ -e "$cl" ] || continue
    name=$(basename "$cl" .c-l)
    mkdir -p "$WORK/$name"
    cp "$cl" "$WORK/$name/"
    run_test "$name" tests "$name"
done

# folder tests: tests/NAME/main.c-l
for dir in tests/*/; do
    dir=${dir%/}
    [ -f "$dir/main.c-l" ] || continue
    name=$(basename "$dir")
    rm -rf "$WORK/$name"
    cp -R "$dir" "$WORK/$name"         # all of it: .c-l, .h, module folders
    run_test "$name" "$dir" main
done

# C project tests: tests/NAME/main.c
for dir in tests/*/; do
    dir=${dir%/}
    [ -f "$dir/main.c" ] || continue
    name=$(basename "$dir")
    work="$WORK/$name"
    rm -rf "$work"
    cp -R "$dir" "$work"
    ok=1
    srcs="$work/main.c"
    for m in "$work"/*.c-l "$work"/*/; do
        [ -e "$m" ] || continue
        m=${m%/}
        if "$CLC" -emit-c "$m" > "$work/log" 2>&1 &&
           "$CLC" -emit-h "$m" >> "$work/log" 2>&1; then
            srcs="$srcs ${m%.c-l}.c"
        else
            echo "FAIL $name: clc failed for $m"
            sed 's/^/    /' "$work/log"
            ok=0
        fi
    done
    if [ "$ok" -eq 1 ]; then
        if ${CC:-cc} -std=c11 -Wall -Wextra -Werror -o "$work/main" $srcs \
               > "$work/log" 2>&1; then
            "$work/main" > "$work/actual" 2>&1
            check "$name" output "$dir/main.out" "$work/actual" || ok=0
        else
            echo "FAIL $name: the C project does not compile"
            sed 's/^/    /' "$work/log"
            ok=0
        fi
    fi
    if [ "$ok" -eq 1 ]; then
        echo "ok   $name"
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
    fi
done

# clc's command line: -o (the program and its C code go there, not next
# to the .c-l file) and flags for the C compiler (-lm, -D, -Wall)
work="$WORK/cli"
rm -rf "$work"
mkdir -p "$work"
if CLC_PATH=tests/cli/lib2 "$CLC" -o "$work/prog" -O0 -lm -DGREETING='"hi"' \
       -Wall -M tests/cli/lib tests/cli/flags.c-l > "$work/log" 2>&1 &&
   [ -f "$work/prog.c" ] && [ ! -e tests/cli/flags.c ]; then
    "$work/prog" a > "$work/actual" 2>&1
    if check cli output tests/cli/flags.out "$work/actual"; then
        echo "ok   cli (-o, -lm, -D, -M, CLC_PATH)"
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
    fi
else
    echo "FAIL cli: does not build with -o and C flags (or wrote next to the .c-l)"
    sed 's/^/    /' "$work/log"
    fail=$((fail + 1))
fi

# -checks: a bad slice index stops the program with file:line
work="$WORK/checks"
rm -rf "$work"
mkdir -p "$work"
if "$CLC" -checks -o "$work/prog" tests/cli/checks.c-l > "$work/log" 2>&1; then
    # (it aborts: no core file; the shell's "Aborted" line is not its output)
    sh -c 'ulimit -c 0; "$1" > "$2" 2>&1; true' sh "$work/prog" "$work/raw" 2>/dev/null
    grep -v '^Aborted' "$work/raw" > "$work/actual"
    if check checks output tests/cli/checks.out "$work/actual"; then
        echo "ok   checks (-checks)"
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
    fi
else
    echo "FAIL checks: does not build with -checks"
    sed 's/^/    /' "$work/log"
    fail=$((fail + 1))
fi

# clc compiles itself: its sources (src/*.c-l) through clc give stage 2
# C, built into clc2; clc2 compiles them again (stage 3), and that must
# be the same C as stage 2. clc2 must also write the same C as clc for
# every one-file test. (bootstrap/ is checked too: it must build.)
work="$WORK/selfhost"
rm -rf "$work"
mkdir -p "$work/s2" "$work/s3"
ok=1
for f in src/*.c-l; do
    b=$(basename "$f" .c-l)
    if ! CLC_HOME=. "$CLC" -emit-c -o "$work/s2/$b.c" "$f" > "$work/log" 2>&1; then
        echo "FAIL selfhost: clc can't compile its own $f"
        sed 's/^/    /' "$work/log" | head -5
        ok=0
        break
    fi
done
if [ "$ok" -eq 1 ] && ! ${CC:-cc} -std=c11 -w -I src -o "$work/clc2" "$work"/s2/*.c \
        > "$work/log" 2>&1; then
    echo "FAIL selfhost: clc built by clc does not build"
    sed 's/^/    /' "$work/log" | head -5
    ok=0
fi
if [ "$ok" -eq 1 ]; then
    for f in src/*.c-l; do
        b=$(basename "$f" .c-l)
        CLC_HOME=. "$work/clc2" -emit-c -o "$work/s3/$b.c" "$f" > /dev/null 2>&1
        if ! cmp -s "$work/s2/$b.c" "$work/s3/$b.c"; then
            echo "FAIL selfhost: clc built by clc writes other C for its own $f"
            ok=0
            break
        fi
    done
fi
if [ "$ok" -eq 1 ]; then
    for t in tests/*.c-l; do
        "$CLC" -print-c "$t" > "$work/a.c" 2>&1
        CLC_HOME=. "$work/clc2" -print-c "$t" > "$work/b.c" 2>&1
        if ! cmp -s "$work/a.c" "$work/b.c"; then
            echo "FAIL selfhost: clc built by clc writes other C for $t"
            ok=0
            break
        fi
    done
fi
if [ "$ok" -eq 1 ] && ! ${CC:-cc} -std=c11 -w -I src -o "$work/clc0" bootstrap/*.c \
        > "$work/log" 2>&1; then
    echo "FAIL selfhost: bootstrap/*.c does not build"
    sed 's/^/    /' "$work/log" | head -5
    ok=0
fi
if [ "$ok" -eq 1 ]; then
    echo "ok   selfhost (clc compiles itself to the same C; bootstrap builds)"
    pass=$((pass + 1))
else
    fail=$((fail + 1))
fi

# Type trees: every declaration and type of every .c-l file here and of
# clc's own sources is read into a tree and printed back from it, and
# must be what was written (clc -decls: exit code 2 if one is not; 1 for
# a file that doesn't load, like most error tests: those are skipped).
work="$WORK/decls"
rm -rf "$work"
mkdir -p "$work"
ok=1
count=0
for f in $(find tests cl std src -name '*.c-l' | sort); do
    "$CLC" -decls "$f" > /dev/null 2> "$work/log"
    code=$?
    if [ "$code" -eq 2 ]; then
        echo "FAIL decls: a declaration of $f reads back differently"
        sed 's/^/    /' "$work/log" | head -5
        ok=0
    elif [ "$code" -eq 0 ]; then
        count=$((count + 1))
    fi
done
if [ "$ok" -eq 1 ] && [ "$count" -gt 150 ]; then
    echo "ok   decls (every declaration of $count files reads back the same)"
    pass=$((pass + 1))
else
    [ "$ok" -eq 1 ] && echo "FAIL decls: only $count files could be read"
    fail=$((fail + 1))
fi

# c-like's lexer in c-like (cl/tokens.c-l): it must print exactly what
# clc -tokens prints (tokens, errors and exit code) for every .c-l file
work="$WORK/cl"
rm -rf "$work"
cp -R cl "$work"
if "$CLC" "$work/tokens.c-l" > "$work/log" 2>&1; then
    ok=1
    for f in $(find tests cl std src -name '*.c-l' | sort); do
        "$CLC" -tokens "$f" > "$work/a.out" 2> "$work/a.err"; ea=$?
        "$work/tokens" "$f" > "$work/b.out" 2> "$work/b.err"; eb=$?
        if ! cmp -s "$work/a.out" "$work/b.out" ||
           ! cmp -s "$work/a.err" "$work/b.err" || [ "$ea" != "$eb" ]; then
            echo "FAIL cl/tokens: differs from clc -tokens for $f"
            ok=0
            break
        fi
    done
    if [ "$ok" -eq 1 ]; then
        echo "ok   cl/tokens (same as clc -tokens on every .c-l file)"
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
    fi
else
    echo "FAIL cl/tokens: does not compile"
    sed 's/^/    /' "$work/log"
    fail=$((fail + 1))
fi

# The new clc (clc/, plan.c-l step 59), being written: what it can do so
# far must come out exactly as the old clc's (output, errors and exit
# code) for every .c-l file: -tokens, -parse, -decls, -types, -print-c and
# -rewrites (loading with every rewrite: each file's module, names, tree,
# C names, the generics' versions); and -facts.
work="$WORK/clc-new"
rm -rf "$work"
mkdir -p "$work"
if "$CLC" clc/clc.c-l -o "$work/clc" > "$work/log" 2>&1; then
    ok=1
    for f in $(find tests cl std src clc -name '*.c-l' | sort); do
        for mode in -tokens -parse -decls -types -rewrites -print-c; do
            CLC_HOME=. "$CLC" $mode "$f" > "$work/a.out" 2> "$work/a.err"; ea=$?
            CLC_HOME=. "$work/clc" $mode "$f" > "$work/b.out" 2> "$work/b.err"; eb=$?
            if ! cmp -s "$work/a.out" "$work/b.out" ||
               ! cmp -s "$work/a.err" "$work/b.err" || [ "$ea" != "$eb" ]; then
                echo "FAIL clc-new: $mode differs from the old clc for $f"
                ok=0
                break 2
            fi
        done
    done
    "$CLC" -facts > "$work/a.out"
    "$work/clc" -facts > "$work/b.out"
    if [ "$ok" -eq 1 ] && ! cmp -s "$work/a.out" "$work/b.out"; then
        echo "FAIL clc-new: -facts differs from the old clc"
        ok=0
    fi
    if [ "$ok" -eq 1 ]; then
        echo "ok   clc-new (-tokens, -parse, -decls, -types, -rewrites, -print-c same as the old clc on every .c-l file; -facts)"
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
    fi
else
    echo "FAIL clc-new: does not compile"
    sed 's/^/    /' "$work/log"
    fail=$((fail + 1))
fi

# Macro expansion (clc -expand): for every .c-l file, the C compiler's
# own expansion (cc -E) of the file must make the same tokens as cc -E of
# the file clc expanded first. (# lines that are not macros are taken out
# of both; a file that says "expand: more than C" uses what C can't do,
# like a , in a block given to a macro.)
work="$WORK/expand"
rm -rf "$work"
mkdir -p "$work"
strip_lines() {
    sed -E 's/^[ \t]*#[ \t]*(include|module|import|generic|pragma|line|error|warning).*$//'
}
ok=1
count=0
for f in $(find tests cl std src -name '*.c-l' -not -path 'tests/errors/*' | sort); do
    grep -q 'expand: more than C' "$f" && continue
    "$CLC" -expand "$f" > "$work/b.txt" 2> /dev/null || continue
    CLC_NO_EXPAND=1 "$CLC" -expand "$f" 2> /dev/null | strip_lines > "$work/a.c"
    strip_lines < "$work/b.txt" > "$work/b.c"
    for x in a b; do
        (cd "$work" && cp "$x.c" in.c && cc -E -P -x c in.c > "$x.c-l" 2> /dev/null)
        "$CLC" -tokens "$work/$x.c-l" 2>&1 | sed -E 's/^ *[0-9]+:[0-9]+ +//' > "$work/$x.tok"
    done
    count=$((count + 1))
    if ! cmp -s "$work/a.tok" "$work/b.tok"; then
        echo "FAIL expand: clc expands the macros of $f not like cc -E"
        diff "$work/a.tok" "$work/b.tok" | head -10 | sed 's/^/    /'
        ok=0
        break
    fi
done
if [ "$ok" -eq 1 ] && [ "$count" -gt 100 ]; then
    echo "ok   expand (macros like cc -E on $count .c-l files)"
    pass=$((pass + 1))
else
    [ "$ok" -eq 1 ] && echo "FAIL expand: only $count files could be compared"
    fail=$((fail + 1))
fi

# error tests: tests/errors/NAME.c-l + NAME.err
for err in tests/errors/*.err; do
    [ -e "$err" ] || continue
    name=errors/$(basename "$err" .err)
    mkdir -p "$WORK/$name"
    # -print-c: no files are written and the C compiler is not run
    if "$CLC" -print-c "tests/$name.c-l" > /dev/null 2> "$WORK/$name/stderr"; then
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
