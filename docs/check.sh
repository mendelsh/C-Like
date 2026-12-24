#!/bin/sh
# docs/check.sh: every ```c block in docs/*.md built (and run) by clc, some
# at once (JOBS, default the cores).
#
#     docs/check.sh            (from the repo root, after make)
#
# A block is one of:
#   - a program (it has main): built and run; a ```output block right
#     after it is what it must print
#   - a file of a several-file example: its first line is // file: dir/x.c-l;
#     each dir/main.c-l is built and run in dir (with the arguments of its
#     line "// run: ARGS", if any; then the same ```output rule)
#   - "// error" as its first line: clc (or the C compiler) must refuse it
#   - anything else (a part): built at the top level with an empty main,
#     else as main's body (its # lines moved to the top)
# CLC (default build/clc) is the compiler.

CLC=${CLC:-$PWD/build/clc}
CLC_HOME=${CLC_HOME:-$PWD}
export CLC CLC_HOME

# The program $1 (its path without .c-l) built, run in folder $2 with the
# arguments $5, compared with $3 if that is there; $4: its name in messages.
build_and_run() {
    if ! "$CLC" -O0 -o "$1" "$1.c-l" > "$1.err" 2>&1; then
        echo "FAIL (build): $4"; sed 's/^/    /' "$1.err" | head -8; return
    fi
    # (the examples of a doc share its folder: their files' names differ)
    if ! (cd "$2" && "$1" $5) > "$1.got" 2>&1; then
        echo "FAIL (run): $4"; return
    fi
    if [ -f "$3" ] && ! cmp -s "$1.got" "$3"; then
        echo "FAIL (output): $4"; diff "$3" "$1.got" | head -8 | sed 's/^/    /'
    fi
}

# docs/check.sh --one FILE NAME: one block, or one several-file example
if [ "$1" = "--one" ]; then
    src=$2 name=$3
    case "$src" in
    */files/*/main.c-l)
        ex=$(dirname "$src")
        build_and_run "$ex/main" "$ex" "$ex/expected.out" "$name" \
                      "$(sed -n 's|^// run: ||p' "$src" | head -1)"
        exit 0 ;;
    esac
    base=${src%.c-l}
    case "$(head -1 "$src")" in
    "// error"*)
        if "$CLC" -emit-c -o "$base.x.c" "$src" >/dev/null 2>&1 &&
           cc -std=c11 -fsyntax-only -w "$base.x.c" >/dev/null 2>&1; then
            echo "FAIL (should be refused): $name"
        fi
        exit 0 ;;
    esac
    prog=$base
    if ! grep -q 'main *(' "$src"; then
        prog=${base}_top
        { cat "$src"; echo; echo "int main(void) { return 0; }"; } > "$prog.c-l"
        if ! "$CLC" -O0 -o "$prog" "$prog.c-l" >/dev/null 2>&1; then
            prog=${base}_in
            { grep '^#' "$src"; echo "int main(void) {"; grep -v '^#' "$src"; echo "return 0; }"; } > "$prog.c-l"
        fi
    fi
    mkdir -p "$base.run"
    build_and_run "$prog" "$base.run" "$base.out" "$name" ""
    exit 0
fi

OUT=${TMPDIR:-/tmp}/clc-docs-check.$$
mkdir -p "$OUT"
: > "$OUT/list"

for md in docs/*.md; do
    dir="$OUT/$(basename "$md" .md)"
    mkdir -p "$dir"
    # split the doc: block N to $dir/bN.c-l (c) or $dir/bN.out (output
    # right after a c block)
    awk -v dir="$dir" '
        /^```c$/       { n++; f = dir "/b" n ".c-l"; inb = 1; last = "c"; next }
        /^```output$/  { if (last == "c") { f = dir "/b" n ".out"; inb = 1 } else { f = "/dev/null"; inb = 1 } last = ""; next }
        /^```/ && inb  { inb = 0; close(f); next }
        /^```/         { last = ""; inb = 2; next }
        inb == 1       { print > f; next }
        inb == 2       { next }
        /[^ \t]/       { last = "" }
    ' "$md"

    for src in "$dir"/b*.c-l; do
        [ -f "$src" ] || continue
        first=$(head -1 "$src")
        case "$first" in
        "// file: "*)
            path=$(echo "$first" | sed 's|// file: ||')
            mkdir -p "$dir/files/$(dirname "$path")"
            cp "$src" "$dir/files/$path"
            [ -f "${src%.c-l}.out" ] && cp "${src%.c-l}.out" "$dir/files/$(dirname "$path")/expected.out"
            echo "-" >> "$OUT/list" ;;
        *)
            printf '%s\n%s\n' "$src" "$md block $(basename "$src" .c-l | sed 's/b//')" >> "$OUT/list" ;;
        esac
    done
    for main in "$dir"/files/*/main.c-l; do
        [ -f "$main" ] || continue
        printf '%s\n%s\n' "$main" "$md example $(basename "$(dirname "$main")")" >> "$OUT/list"
    done
done

# (a line "-": a file of an example, counted as before, checked with it)
files=$(grep -c '^-$' "$OUT/list")
total=$(($(grep -vc '^-$' "$OUT/list") / 2 + files))
grep -v '^-$' "$OUT/list" | tr '\n' '\0' |
    xargs -0 -n 2 -P "${JOBS:-$(getconf _NPROCESSORS_ONLN)}" "$0" --one > "$OUT/said"
cat "$OUT/said"
fail=$(grep -c '^FAIL' "$OUT/said")
echo "$((total - fail)) / $total doc examples pass"
rm -rf "$OUT"
[ "$fail" -eq 0 ]
