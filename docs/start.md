# C-Like in one page

C-Like is C11 plus a few features, compiled by `clc` into **one** `.c` file
and built with gcc, clang or MSVC (Linux, Windows; macOS isn't tried yet). Valid C is valid
C-Like. **Write C-Like, not C**: use the features below and `std/` instead
of hand-rolled C.

Docs: this page → [language.md](language.md) (every feature, with
examples) → [std.md](std.md) (the library) → [gpu.md](gpu.md) (the GPU)
and [gfx.md](gfx.md) (3D) → [app.md](app.md) (layout,
build, a complete program). `README.md` is the short syntax sheet.

## Get clc

```sh
make                      # builds build/clc from bootstrap/clc.c (needs a C compiler)
export PATH=$PWD/build:$PATH
clc -run hello.c-l        # build with -O1 and run (plain clc: -O2)
clc -release -o hello hello.c-l   # for what you ship: fastest code, slower build
make test                 # all of clc's tests
make test T="std_bc gpu"  # only those whose names have one of the words
```

`clc` finds `std/` next to its binary or one folder up (or `CLC_HOME`).
Files end in `.c-l`.

## The whole language in one program

```c
#include <stdio.h>
#import std/list                  // clc's library: std/list.c-l
#import std/str

struct point { int x, y; };       // `point` works without `struct` or a typedef

[T] T biggest(const T v[..]) {    // a generic; v is a slice (pointer + length)
    T b = v[0];
    for (size_t i = 1; i < v.len; i++) if (v[i] > b) b = v[i];
    return b;
}

point step(point p, int by = 1) { // a default parameter
    return {p.x + by, p.y + by};  // { } takes the return type
}

int main(void) {
    int[] nums = {4, 9, 2};       // array, type before the name; nums.len is 3
    [int]list.List l = {};        // a growing list (also a slice)
    defer l.free();               // runs when main's block is left, any way
    for (size_t i = 0; i < nums.len; i++) l.push(nums[i] * 10);

    point *p = &(point){1, 2};
    *p = step(*p);                // step(*p, 1)
    p.x += 1;                     // . works on pointers

    str.Str word = "  hi  ";      // a string slice: no '\0' needed
    word = word.trim();           // a module function called as a method

    uint32_t r = 0x80000001u <<< 1;                  // rotate; <stdint.h> built in
    printf("%d %d %d %d %.*s %u %d\n", biggest(nums), biggest(l), p.x, p.y,
           (int)word.len, word.ptr, r, 2 ^^ 10);    // ^^ is power
    return 0;
}
```
```output
9 90 3 3 hi 3 1024
```

## What C-Like adds, at a glance

| feature | example | details |
|---|---|---|
| built-in `bool`, `uint8_t`, `size_t`, ... | never `#include <stdint.h>` / `<stddef.h>` / `<stdbool.h>` | [language](language.md#built-in) |
| tag names alone | `point p;` for `struct point` | [language](language.md#built-in) |
| `.` on pointers | `p.x` is `p->x` | [language](language.md#-on-pointers) |
| arrays, type first, `.len` | `int[4] a; a.len` | [language](language.md#arrays-type-before-the-name) |
| slices | `int[..] s = a; s[1..3]; s.len` | [language](language.md#slices) |
| `{ }` from context | `f({1, 2}); p = {3, 4}; return {x, y};` | [language](language.md#--from-where-it-goes) |
| default parameters | `void f(int n, bool v = false)` | [language](language.md#default-parameters) |
| `defer` | `defer fclose(f);` | [language](language.md#defer) |
| nested functions | `int cmp(...) { ... }` inside a function | [language](language.md#nested-functions) |
| operators | `<<<` `>>>` rotate, `^^` power, `@` dot / matrix product | [language](language.md#new-operators) |
| modules | `#module geo`, `#import geo`, `geo.make()` | [language](language.md#modules) |
| receivers, `$` operators | `l.push(5)`, `a $with b` | [language](language.md#receivers-and--operators) |
| generics | `[T] T max(T a, T b)`, `[int]list.List` | [language](language.md#generics) |
| generic modules | `#generic T, CAP = 16` | [language](language.md#generic-modules) |
| compile-time types | `type.kind(T, struct)`, `type.name(T)`, `field.ITER(...)`, `field.ITER_ENUM(...)` | [language](language.md#types-and-fields-at-compile-time) |
| macros | `#macro ... #endmacro`; C-Like inside macros | [language](language.md#macros) |

## Rules that bite

1. **Receivers (`x.f()`) only work on a type defined in a module**, with
   `f` in that module. Put app types in modules (see [app.md](app.md)).
2. **`#import` each module a file names**, std ones too.
3. Empty std list: `{}` (`{0}` would be a list holding one 0).
4. A string literal turned into a slice has no `'\0'`: after
   `str.Str s = "abc";` `s.len` is 3 (but `"abc".len` itself is the array's
   4). Print slices with `printf("%.*s", (int)s.len, s.ptr)` or
   `str.println(s)`.
5. A slice of a std list is invalid after the list grows; free lists with
   `l.free()`, not `free(l.ptr)`.
6. `defer` belongs right after the acquire; `if (x) defer f();` is an
   error (write `defer if (x) f();`).
7. Nested functions can't read the outer function's locals.
8. Some errors come from the C compiler on the generated C; they point at
   your `.c-l` line. `clc -emit-c` shows the C when in doubt.
9. A main-file function is a plain C function: one named like a C
   library one (`read`, `write`, `open`, `close`, `send`, `index`) takes
   its place for the whole program, libraries too (a GPU driver's
   `read()` calls yours: a crash far away). Pick another name, make it
   `static`, or put it in a module (module functions get their own C names).

More in [language.md#gotchas-and-limits](language.md#gotchas-and-limits).
