#!/bin/sh
# docs/check.sh: every ```c block in docs/*.md built (and run) by clc.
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
export CLC_HOME
OUT=${TMPDIR:-/tmp}/clc-docs-check.$$
mkdir -p "$OUT"
fail=0
total=0

for md in docs/*.md; do
    doc=$(basename "$md" .md)
    dir="$OUT/$doc"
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
        total=$((total + 1))
        name="$md block $(basename "$src" .c-l | sed 's/b//')"
        first=$(head -1 "$src")
        case "$first" in
        "// file: "*)
            path=$(echo "$first" | sed 's|// file: ||')
            mkdir -p "$dir/files/$(dirname "$path")"
            cp "$src" "$dir/files/$path"
            [ -f "${src%.c-l}.out" ] && cp "${src%.c-l}.out" "$dir/files/$(dirname "$path")/expected.out"
            continue ;;
        "// error"*)
            if "$CLC" -emit-c -o "$dir/x.c" "$src" >/dev/null 2>&1 &&
               cc -std=c11 -fsyntax-only -w "$dir/x.c" >/dev/null 2>&1; then
                echo "FAIL (should be refused): $name"; fail=$((fail + 1))
            fi
            continue ;;
        esac
        if grep -q 'main *(' "$src"; then
            prog="$src"
        else
            prog="${src%.c-l}_top.c-l"
            { cat "$src"; echo; echo "int main(void) { return 0; }"; } > "$prog"
            if ! "$CLC" -O0 -o "${prog%.c-l}" "$prog" >/dev/null 2>&1; then
                prog="${src%.c-l}_in.c-l"
                { grep '^#' "$src"; echo "int main(void) {"; grep -v '^#' "$src"; echo "return 0; }"; } > "$prog"
            fi
        fi
        if ! "$CLC" -O0 -o "${prog%.c-l}" "$prog" > "$dir/err" 2>&1; then
            echo "FAIL (build): $name"; sed 's/^/    /' "$dir/err" | head -8; fail=$((fail + 1)); continue
        fi
        if ! (cd "$dir" && "${prog%.c-l}") > "$dir/got" 2>&1; then
            echo "FAIL (run): $name"; fail=$((fail + 1)); continue
        fi
        if [ -f "${src%.c-l}.out" ] && ! cmp -s "$dir/got" "${src%.c-l}.out"; then
            echo "FAIL (output): $name"; diff "${src%.c-l}.out" "$dir/got" | head -8 | sed 's/^/    /'
            fail=$((fail + 1))
        fi
    done

    for main in "$dir"/files/*/main.c-l; do
        [ -f "$main" ] || continue
        total=$((total + 1))
        ex=$(dirname "$main")
        name="$md example $(basename "$ex")"
        if ! "$CLC" -O0 -o "$ex/main" "$main" > "$dir/err" 2>&1; then
            echo "FAIL (build): $name"; sed 's/^/    /' "$dir/err" | head -8; fail=$((fail + 1)); continue
        fi
        args=$(sed -n 's|^// run: ||p' "$main" | head -1)
        if ! (cd "$ex" && ./main $args) > "$dir/got" 2>&1; then
            echo "FAIL (run): $name"; fail=$((fail + 1)); continue
        fi
        if [ -f "$ex/expected.out" ] && ! cmp -s "$dir/got" "$ex/expected.out"; then
            echo "FAIL (output): $name"; diff "$ex/expected.out" "$dir/got" | head -8 | sed 's/^/    /'
            fail=$((fail + 1))
        fi
    done
done

echo "$((total - fail)) / $total doc examples pass"
rm -rf "$OUT"
[ "$fail" -eq 0 ]
