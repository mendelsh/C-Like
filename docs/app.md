# Writing an app in c-like

How to lay out, build, debug and ship a real program, with a complete
example. Read [start.md](start.md) first for the language in one page.

## Layout

```text
myapp/
  main.c-l          plain c-like: main(), no #module (its names have no prefix)
  counter.c-l       #module counter     -> #import counter, counter.make()
  net/              a folder module: every .c-l in it starts with #module net
    socket.c-l
    http.c-l
  util/strings.c-l  #module strings     -> #import util/strings
```

- One module per concept, holding its types **and** their functions (that
  is what gives `x.f()` receivers). Code outside any module can't have
  receivers.
- `#import` everything a file names, std modules too: using `list.List` in
  `main.c-l` needs `#import std/list` there even if a module imports it.
- No headers, no prototypes, any order: everything is compiled as one C
  file.
- Private helpers: `static`, or a `static { ... }` block.

## Build

| command | |
|---|---|
| `clc main.c-l` | builds `./main` with `cc` (or `CC=clang`, `CC=cl` for MSVC); no `.c` is left behind |
| `clc -o app main.c-l` | `./app` |
| `clc -run main.c-l args...` | build with `-O1` (quicker to build) and run |
| `clc main.c-l` | optimized: `-O2` by default (`-O0` builds fastest, for a quick try) |
| `clc -release -o app main.c-l` | for what you ship: the program as one C unit, so the C compiler inlines across modules (clc itself runs ~20% faster than its plain build); slower to build, nothing cached |
| `clc -g main.c-l` | debug info: gdb / lldb break and step on `.c-l` lines |
| `clc -checks main.c-l` | slice bounds checks, `file:line` on failure |
| `clc -Wall main.c-l` | C warnings (on the `.c-l` lines) |
| `clc -lm -lfoo -L dir -I dir -pthread -DX=1 main.c-l` | passed to the C compiler (options before the file) |
| `clc -emit-c main.c-l` | only `main.c`: one self-contained C11 file (`cc -std=c11 main.c`, plus `-lm` / `-pthread` if used); its `#if`s keep it portable |
| `clc -emit-h counter.c-l` | `counter.h`, to call a module from C (with `clc -emit-c counter.c-l` for its `.c`) |
| `clc -M dir` / `CLC_PATH=a:b` | more folders for `#import` |

Plain and `-run` builds compile each module's C apart, in parallel, and
keep the objects (`~/.cache/clc/obj`, or `$CLC_CACHE/obj`): a rebuild
compiles only the modules that changed, and programs share std's objects.
(A module that uses a changed one is compiled again only if what it uses of
it changed: a type, an inline function, a generic, a macro.)
Next to each object is a record of its module (`.mod`): while the module's
text, its imports, headers and flags stay the same, clc doesn't read its
functions' bodies either (a program using std/ui with nothing changed: 0.3
s; examples/pbr: 0.5 s). If one of those bodies is needed after all (a
module's function used in GPU code for the first time), clc starts again
with all of them, once.

When nothing at all changed since the last build with the same options
(every file it read, every place it looked for one, the C headers), clc
reads nothing and only links the same objects: about 0.1 s, also for a big
program (`CLC_TIMES=1` says "nothing changed"). A build that gave a warning
is done again, so the warning is seen again. `-run` with no `-O` takes the
objects a plain build (`-O2`) made, where there are some.

| to look into a build | |
|---|---|
| `CLC_TIMES=1` | the time of each step, and each module: known (from its record), its object's key, compiled |
| `CLC_KEEP_C=1` | keeps each module's C (in the cache's `obj/`) |
| `CLC_CACHE_MB=500` | the most the objects may take (else 2048): past it those not used for the longest go, till a quarter is free (looked at once an hour) |
| `CLC_WHOLE=1` | reads every body (no records) |
| `CLC_SPLIT=0` | one unit (as `-release` does, at your `-O`), its C next to the program |

Where a rebuild's time goes: your main file is compiled by the C compiler
whenever it changes (with every generic it uses, at `-O2`), so code that
rarely changes is better in modules. (std/gfx, std/ui and std/physics in
one program: about 3.5 s after an edit, 1 s of it clc's, the rest the C
compiler's on your main file. The first build after a new clc or std
compiles all of them: half a minute.) `clc -O0` is the quickest build,
`-run` (`-O1`) is in between.

A module can carry C code of its own: `#include "lib/x.c"` (next to the
module's file; clc compiles with `-I` its folder, so what `x.c` includes
is found). Its `.c` lines go in that module's unit only: when other
modules call those C functions too, include the `.h` as well
(`#include "lib/x.h"` before it), since the other units get only the
module's `.h` lines (std/crypto/hacl does this). Editing those files
rebuilds the modules that include them (each file's text is in the
object's key, with those it includes itself).

`clc` finds `std/` next to its own binary or one folder up (the repo's
`build/clc` finds the repo's `std/`); `CLC_HOME=dir` overrides. A
Makefile rule:

```make
app: main.c-l $(wildcard *.c-l)
	clc -o $@ main.c-l
```

## Idioms

| C habit | c-like |
|---|---|
| `#include <stdint.h>`, `<stdbool.h>`, `<stddef.h>` | nothing: built in |
| `typedef struct point point;` | nothing: `point p;` works |
| `p->x` | `p.x` |
| `int *a; size_t n;` pairs | `int a[..]` (`a.len`), or `[int]list.List` |
| `sizeof a / sizeof a[0]` | `a.len` |
| `cleanup:` labels, `goto fail` | `defer` right after acquiring |
| `void *` containers, macros per type | `[T]` generics, std `list` / `map` |
| `char *` + `strlen` everywhere | `str.Str` views, `str.Buf` builders; `%.*s` to print |
| `malloc(n * sizeof *p)` | `T *p = mem.alloc(n);` |
| `foo_push(&l, x)` | `l.push(x)` (a receiver) |
| a long `#define` with `\` | `#macro ... #endmacro` |
| `pow(a, b)` | `a ^^ b` |
| a prototype at the top | not needed |

Names: `lower_case` functions and variables, `UPPER_CASE` constants,
types with a capital, several words as `Light_Type` (std's are
`gltf.LightType`: its own style, kept). See [language.md#names](language.md#names).

Error handling: return `bool` (or a NULL pointer / an empty slice), keep
the reason where a `why()` can give it (`gpu.why()`, `image.why()`,
`json.Doc.why`), and let `defer` clean up on every path.

## A complete example: `words`

Counts the words of some files and prints the most frequent ones. It uses
a module with receivers, `defer`, a nested function, std's generic
containers (`map`, `list`, `sort` with a custom order), an arena,
`str` slices, and `file`.

```c
// file: words/counter.c-l
#module counter

#include <ctype.h>
#import std/str
#import std/map
#import std/list
#import std/arena
#import std/sort
#import std/mem

struct Entry { str.Str word; size_t n; };

struct Counts {
    [str.Str, size_t]map.Map *index;     // word -> its place in entries
    [Entry]list.List entries;
    arena.Arena text;                    // the words' chars (lowercased copies)
};

Counts make(void) {
    Counts c = {0};
    c.index = map.create_map();          // NULL with no memory: acts empty
    return c;
}

void free(Counts *c) {
    c.index.free();
    c.entries.free();
    c.text.free_all();
}

// One more of word.
bool add(Counts *c, str.Str word) {
    size_t *at = c.index.get_ptr(&word);
    if (at) {
        c.entries[*at].n++;
        return true;
    }
    char *copy = c.text.alloc(word.len);
    if (!copy) return false;
    mem.copy(copy, word.ptr, word.len);
    str.Str w = copy[0..word.len];
    size_t i = c.entries.len;
    c.entries.push({w, 1});
    return c.entries.len > i && c.index.add(&w, &i);
}

// Every word of text (letters, digits, _), lowercased.
bool add_text(Counts *c, str.Str text) {
    bool letter(char ch) { return isalnum((unsigned char)ch) || ch == '_'; }
    char low[64];
    size_t i = 0;
    while (i < text.len) {
        while (i < text.len && !letter(text[i])) i++;
        size_t start = i;
        while (i < text.len && letter(text[i])) i++;
        size_t n = i - start;
        if (n == 0 || n > low.len) continue;            // skip very long ones
        mem.copy(low, text.ptr + start, n);
        str.lower(low[0..n]);
        if (!c.add(low[0..n])) return false;
    }
    return true;
}

// The entries, most frequent first (a new list: free it).
[Entry]list.List sorted(const Counts *c) {
    bool more(const Entry *a, const Entry *b) {
        return a.n != b.n ? a.n > b.n : str.cmp(a.word, b.word) < 0;
    }
    [Entry]list.List out = {};
    out.append(c.entries);
    [Entry, more]sort.sort(out);
    return out;
}
```

```c
// file: words/main.c-l
// words: the most frequent words of some files.
//
//     clc main.c-l && ./main [-n N] file...
// run: -n 5 main.c-l counter.c-l
#include <stdio.h>
#include <stdlib.h>
#import std/file
#import std/list
#import std/mem
#import std/str
#import counter

int main(int argc, char **argv) {
    size_t top = 10;
    int first = 1;
    if (argc > 2 && str.eq(str.from_c(argv[1]), "-n")) {
        top = (size_t)atoi(argv[2]);
        first = 3;
    }
    if (first >= argc) {
        fprintf(stderr, "usage: %s [-n N] file...\n", argv[0]);
        return 2;
    }

    counter.Counts c = counter.make();
    defer c.free();
    for (int i = first; i < argc; i++) {
        char text[..] = file.read_all(str.from_c(argv[i]));
        if (!text.ptr) {
            fprintf(stderr, "can't read %s\n", argv[i]);
            return 1;
        }
        defer mem.free(text.ptr);
        if (!c.add_text(text)) {
            fprintf(stderr, "out of memory\n");
            return 1;
        }
    }

    [counter.Entry]list.List best = c.sorted();
    defer best.free();
    for (size_t i = 0; i < best.len && i < top; i++)
        printf("%5zu  %.*s\n", best[i].n, (int)best[i].word.len, best[i].word.ptr);
    printf("%zu words, %zu different\n", total(c.entries), c.entries.len);
    return 0;
}

size_t total(const counter.Entry e[..]) {
    size_t n = 0;
    for (size_t i = 0; i < e.len; i++) n += e[i].n;
    return n;
}
```

```output
   30  c
   29  i
   28  n
   17  str
   15  text
530 words, 131 different
```

Things to notice:

- `c.add_text(text)` on a `counter.Counts` is `counter.add_text(&c, text)`;
  `c.entries.push(...)` with `c` a pointer is `c->entries = list.push(c->entries, ...)`.
- `defer c.free();` right after `counter.make()`; the per-file
  `defer mem.free(text.ptr);` runs at the end of each loop pass.
- `[Entry, more]sort.sort(out)` sorts with the nested function `more`;
  a nested function can't use the outer function's locals.
- `Counts c = {0}; c.index = map.create_map();` rather than
  `return {map.create_map(), ...}`: a generic call inside a `{ }` item can't
  see its type (write `[str.Str, size_t]map.create_map()` there, or assign
  it as here).
- `total` is used before it is written: no prototypes needed.

## Calling C, and from C

```c
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int by_len(const void *a, const void *b) {
    return (int)strlen(*(char *const *)a) - (int)strlen(*(char *const *)b);
}

int main(void) {
    const char *names[] = {"three", "a", "be"};
    qsort(names, names.len, sizeof names[0], by_len);    // a plain C call
    printf("%s %s %s\n", names[0], names[1], names[2]);
    return 0;
}
```
```output
a be three
```

From C: `clc -emit-h counter.c-l` and `clc -emit-c counter.c-l` give
`counter.h` / `counter.c`; C calls `cl_module_counter_make()` (generic
versions are named like `cl_module_list_push__int`). See
`tests/c_project/` for a working setup.

## Graphics and windows

For a window, GPU compute or 3D drawing start from `examples/window.c-l`
(a lit cube in a window, keys and mouse), `examples/triangle.c-l` (the
smallest draw), `examples/model.c-l` (a glTF model) or
`examples/terrain.c-l` (a land to walk on, balls on it, woods in pieces), and the GPU section
of [README.md](../README.md#gpu-compute-on-vulkan). Needs Vulkan, and
`glslc` to build. Always `defer gpu.close();` and `defer win.close();`
right after opening.
