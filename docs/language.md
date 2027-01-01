# C-Like language reference

Everything C-Like adds to C, with examples that build with the current
`clc` (`docs/check.sh` builds and runs every one). Valid C stays valid
C-Like, so anything not listed here is plain C11.

Contents: [Built in](#built-in) · [`.` and `->`](#-on-pointers) ·
[Arrays](#arrays-type-before-the-name) · [Slices](#slices) ·
[Strings](#strings) · [`{ }` from context](#--from-where-it-goes) ·
[Defaults](#default-parameters) · [defer](#defer) ·
[Nested functions](#nested-functions) · [Operators](#new-operators) ·
[Modules](#modules) · [Receivers and `$`](#receivers-and--operators) ·
[Generics](#generics) · [Generic modules](#generic-modules) ·
[Fields that cost nothing](#fields-that-cost-nothing) ·
[Types at compile time](#types-and-fields-at-compile-time) ·
[Macros](#macros) · [`#if`](#if-and-platforms) · [C interop](#c-interop) ·
[Reserved](#reserved-names) · [Gotchas](#gotchas-and-limits)

## Built in

No `#include` needed (and never write `#include <stdint.h>` / `<stddef.h>`):

| name | |
|---|---|
| `bool`, `true`, `false` | like C23 |
| `int8_t` … `uint64_t`, `intptr_t`, `uintptr_t`, `size_t`, `ptrdiff_t`, `NULL`, `offsetof`, ... | all of `<stdint.h>` / `<stddef.h>` |
| `alignof`, `alignas` | like C23 |
| `thread_local` | like C23: `static thread_local int x;` (each thread its own; [`std/thread`](std.md#thread)) |
| struct / union / enum tags | usable without the keyword: `point p;` after `struct point {...};` |

```c
#include <stdio.h>

struct node { int value; node *next; };      // node: no typedef needed
enum color { RED, GREEN };

bool odd(int64_t n) { return n % 2 != 0; }

int main(void) {
    node b = {2, NULL}, a = {1, &b};
    color c = GREEN;
    uint8_t small = 200;
    size_t al = alignof(node);
    printf("%d %d %d %d %d\n", a.next.value, c, small, odd(7), al >= 4);
    return 0;
}
```
```output
2 1 200 1 1
```

## `.` on pointers

`p.x` is `p->x`, through any number of pointers: with `point **pp`,
`pp.x` is `(*pp)->x` (as receiver calls `pp.f()` pass `*pp`). `->` still
works (C's: through exactly one). A member of an anonymous struct or union
(C11) is the outer struct's: `shape.hull.r` with `union { ... Hull *hull; };`
in the struct, also a C header's.

## Arrays: type before the name

| C-Like | C | |
|---|---|---|
| `int[4] a, b;` | `int a[4], b[4];` | both arrays |
| `int[] c = {5, 6, 7};` | `int c[] = {...};` | length from the items (any type: `Spot[] s = {{1, 2}, {3, 4}};`) |
| `int[2][3] g;` | `int g[2][3];` | 2 arrays of 3 |
| `int[4] *p;` | `int (*p)[4];` | pointer to an array |
| `int *[4] q;` | `int *q[4];` | 4 pointers |

`a.len` is a constant (`sizeof a / sizeof a[0]`), on any array: locals,
fields, `g[0].len`. A parameter written `int[4] a` keeps its `.len` and a
call must pass an array of at least 4 (C's `int a[4]` parameter is a
pointer, no `.len`).

```c
#include <stdio.h>

struct grid { int[2][3] cells; };

int total(int[4] a) {
    int s = 0;
    for (size_t i = 0; i < a.len; i++) s += a[i];
    return s;
}

int main(void) {
    int[] c = {5, 6, 7, 8};
    grid g = {0};
    printf("%zu %zu %zu %d\n", c.len, g.cells.len, g.cells[0].len, total(c));
    return 0;
}
```
```output
4 2 3 26
```

## Slices

`T[..]` (or `T s[..]`) is a pointer and a length: `s.ptr`, `s.len`.
Arrays, string literals, std lists and `{ }` lists convert to a slice where
one is wanted.

```c
#include <stdio.h>

int sum(const int v[..]) {
    int s = 0;
    for (size_t i = 0; i < v.len; i++) s += v[i];
    return s;
}

int main(void) {
    int[] a = {1, 5, 9, 2};
    int[..] s = a;                       // the whole array
    printf("%d %d %d\n", sum(a), sum(s[1..3]), sum({10, 20}));
    printf("%zu %zu %zu\n", s[2..].len, s[..1].len, s.len);
    int[..] t = {7, 8};                  // a slice over new storage
    t[0] = 1;
    printf("%d\n", sum(t));
    return 0;
}
```
```output
17 14 30
2 1 4
9
```

- `s[lo..hi]` (hi not included), `s[lo..]`, `s[..hi]`; also on arrays.
- `clc -checks` stops the program with `file:line` on an index outside a
  slice (off by default: no cost).
- A function may return a slice: `char[..] read_all(...)`.
- A slice of a struct can be a struct field: `struct shape { int sides[..]; };`.
- Receivers (`s.f()`) don't work on a plain `int[..]`; they do on a
  module's slice typedef (`typedef int Nums[..];` in a module).

## Strings

A string literal given where a slice is wanted is a `const char[..]` of
its chars (no `'\0'` counted): `str.Str s = "two";` has `s.len` 3. `char s[..] = "abc"` (not const) gets its own writable
copy. Print a slice with `%.*s`, or use `std/str`:

```c
#include <stdio.h>
#import std/str

void shout(char s[..]) { str.upper(s); }

int main(void) {
    const char name[..] = "c-like";
    char buf[..] = "hello";              // a writable copy
    shout(buf);
    printf("%.*s %zu %.*s\n", (int)name.len, name.ptr, name.len, (int)buf.len, buf.ptr);
    str.Str key, value;
    if (str.cut("size = 42", "=", &key, &value)) {
        int64_t n = 0;
        str.to_int(value.trim(), &n);
        str.println(key.trim());
        printf("%lld\n", (long long)n);
    }
    return 0;
}
```
```output
c-like 6 HELLO
size
42
```

A C array keeps C's rule: `char a[] = "two"` is 4 chars (its `'\0'`
too), and so is `"two".len` (the literal is an array until it becomes a
slice); use `str.from_c(a)` or `a[0..3]` for the text.

## `{ }` from where it goes

A bare `{ ... }` takes the type of its destination: a parameter, an
assignment, a `return`, a default value.

```c
#include <stdio.h>

struct point { int x, y; };

point add(point a, point b) { return {a.x + b.x, a.y + b.y}; }

int main(void) {
    point p = {1, 2};
    p = {3, 4};                          // assignment
    point q = add(p, {10, 20});          // argument
    printf("%d %d\n", q.x, q.y);
    return 0;
}
```
```output
13 24
```

## Default parameters

Trailing parameters can have defaults, written on the definition (or the
first declaration). Evaluated at each call, and written as an argument there
would be: `vec3 up = UP * 2.0f`, or an array where a slice goes. Calls
through a C function pointer get none. In GPU code too.

```c
#include <stdio.h>

struct style { int width; char fill; };

void bar(int n, style s = {10, '#'}, bool newline = true) {
    for (int i = 0; i < n * s.width / 10; i++) putchar(s.fill);
    if (newline) putchar('\n');
}

int main(void) {
    bar(3);                    // bar(3, {10, '#'}, true)
    bar(2, {20, '*'});
    bar(1, {10, '-'}, false);
    putchar('\n');
    return 0;
}
```
```output
###
****
-
```

## defer

`defer stmt;` or `defer { ... }` runs when its enclosing `{ }` is left:
the end, `return`, `break`, `continue`, `goto`. Last one first. `return x`
reads `x` before the defers run. No cost: the code is copied to each exit.
Write it right after acquiring the resource. The names in it mean what they
mean where it's written, also when it runs inside a block with a variable of
the same name.

```c
#include <stdio.h>
#include <stdlib.h>

int parse(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    defer fclose(f);
    char *buf = malloc(64);
    if (!buf) return -2;                 // fclose runs
    defer free(buf);
    return (int)fread(buf, 1, 64, f);    // read first, then free, then fclose
}

int main(void) {
    for (int i = 0; i < 2; i++) {
        defer printf("end of pass %d\n", i);     // once per pass
        printf("pass %d\n", i);
    }
    printf("%d\n", parse("/no/such/file"));
    return 0;
}
```
```output
pass 0
end of pass 0
pass 1
end of pass 1
-1
```

A defer inside an `#if` runs only if the C compiler reads that branch.

`if (x) defer f();` is an error (the `if`'s statement is its own block,
so it would run right away): write `defer if (x) f();`.

```c
// error
void f(int x) {
    if (x) defer f(0);
}
```

## Nested functions

A function inside a function body: a plain function whose name only that
block sees (from its line on). It can call itself, other nested ones, and
top-level names, and can be passed as a C function pointer. It **can't**
use the outer function's locals (an error: pass them as arguments).
Its calls work as any function's: defaults, an array or string given to a
slice parameter, `{ ... }` for a struct parameter; inside a generic it can
use `T`. In C it is a `static`
function of its own: no cost.

```c
#include <stdio.h>
#include <stdlib.h>

int sum_digits(const char *s) {
    int digit(char c) { return c >= '0' && c <= '9' ? c - '0' : 0; }
    int total = 0;
    for (; *s; s++) total += digit(*s);
    return total;
}

int main(void) {
    int cmp(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }
    int[] v = {3, 1, 2};
    qsort(v, v.len, sizeof v[0], cmp);
    printf("%d %d%d%d\n", sum_digits("a1b22"), v[0], v[1], v[2]);
    return 0;
}
```
```output
5 123
```

## New operators

| operator | meaning |
|---|---|
| `x <<< n`, `x >>> n` | rotate left / right in x's own size (`uint8_t` rotates in 8 bits); `<<<=`, `>>>=` |
| `a ^^ b` | power. Two integers: exact, wraps, the base's type. A float side: as exact as known. `^^=`. Tighter than `*`, right to left: `-x ^^ 2` is `-(x ^^ 2)`, `2 ^^ 3 ^^ 2` is `2 ^^ 9` |
| `v @ w` | dot product / matrix product / quaternions' product (std/vec types); `@=` |
| `a $f b`, `$f a` | a module function as an operator, see [below](#receivers-and--operators) |

```c
#include <stdio.h>

int main(void) {
    uint8_t b = 0x81;
    uint32_t w = 0x12345678;
    printf("%x %x %x\n", (uint8_t)(b <<< 1), w >>> 8, 1u <<< 31);
    printf("%d %d %g %lld\n", 2 ^^ 10, -3 ^^ 2, 2.0 ^^ 0.5, 10LL ^^ 18);
    return 0;
}
```
```output
3 78123456 80000000
1024 -9 1.41421 1000000000000000000
```

## Modules

A module is one file starting with `#module name`, or a folder whose
`.c-l` files all start with `#module name`. All files of a program end up
in **one** C file: no headers, no prototypes, any order.

```c
// file: modules/geo.c-l
#module geo

#include <math.h>

enum kind { CIRCLE, SQUARE };            // geo.CIRCLE outside
#define MAX_SIDE 100                     // geo.MAX_SIDE outside

struct shape { kind k; double size; };   // geo.shape

shape make(kind k, double size) { return {k, size > MAX_SIDE ? MAX_SIDE : size}; }

double area(shape s) {                   // s.area() outside (a receiver)
    return s.k == CIRCLE ? pi() * s.size * s.size : s.size * s.size;
}

static double pi(void) { return acos(-1.0); }    // private to the module

static {                                 // everything in here is private
    int calls;
}
```

```c
// file: modules/main.c-l
#include <stdio.h>
#import geo                  // geo.c-l next to this file (or a geo/ folder)
#import geo as g             // the same module, another prefix
#import (
    std/list
    std/str as _             // no prefix: Str, Buf, trim(...)
)

int main(void) {
    geo.shape s = geo.make(geo.SQUARE, 3);
    g.shape c = g.make(g.CIRCLE, 1);
    Str t = "  geo  ";
    [double]list.List areas = {};
    defer areas.free();
    areas.push(s.area());
    areas.push(c.area());
    printf("%.2f %.2f %d %.*s\n", areas[0], areas[1], geo.MAX_SIDE,
           (int)t.trim().len, t.trim().ptr);
    return 0;
}
```
```output
9.00 3.14 100 geo
```

| form | |
|---|---|
| `#import name` | `name.c-l` or folder `name/` next to the file, then the project root, then `-M dir` / `CLC_PATH` |
| `#import std/list` | clc's own library (`std/` next to `clc` or one folder up, or `CLC_HOME`) |
| `#import util/net as n` | a path; used as `n.get(...)` |
| `#import std/vec as _` | no prefix in this file |
| `#import ( ... )` | several, one per line |
| `#import c` | `c.free` is C's `free` (when a module has its own `free`); a local struct or vector called `c` hides it, as a local hides any import's prefix |
| `#import "x.h"` | not a module: C's own `#import` |

- Outside its module every top-level name has the prefix: functions,
  globals, types, enum constants, macros (`geo.make`, `geo.shape`,
  `geo.CIRCLE`, `geo.MAX_SIDE`). In C: `cl_module_geo_make`.
- `static` (or a `static { }` block) makes a name private to the module
  (all its files). Everything else is public.
- Code outside any module (`main.c-l` usually) is plain C: its names have
  no prefix.
- No overloading: one name, one function.

## Receivers and `$` operators

A module function can be called on a value of **that module's** type:
`x.f(args)` is `mod.f(x, args)`, with `&` or `*` added to fit the first
parameter. `a $f b` calls a 2-parameter module function infix (level of
`+`), `$f a` a 1-parameter one prefix. A plain struct outside a module has
no receivers: put the type and its functions in a module.

```c
// file: receivers/counter.c-l
#module counter

struct Counter { int n; int step; };

Counter make(int step = 1) { return {0, step}; }
void tick(Counter *c) { c.n += c.step; }           // c.tick()
int value(Counter c) { return c.n; }               // c.value()
Counter plus(Counter c, int k) { c.n += k; return c; }   // c $plus 5
Counter reset(Counter c) { c.n = 0; return c; }    // c.reset(): c = reset(c)
```

```c
// file: receivers/main.c-l
#include <stdio.h>
#import counter

int main(void) {
    counter.Counter c = counter.make(5);
    c.tick();                        // counter.tick(&c)
    c.tick();
    counter.Counter *p = &c;
    p.tick();                        // counter.tick(p)
    printf("%d\n", p.value());       // counter.value(*p)
    c = c $plus 100;
    printf("%d\n", c.value());
    c.reset();                       // as a statement, returning its first
    printf("%d\n", c.value());       // parameter's type: c = reset(c)
    return 0;
}
```
```output
15
115
0
```

The last rule is why std lists work as `l.push(5);` (`l = list.push(l, 5)`).

### One name, a version for each type

A module can have several functions of one name when their first
parameters' types differ: a receiver's type chooses (`b.position()`,
`s.position()`). Call them on a value: `mod.position(b)` and, inside the
module, `position(b)` are errors that say so. In C names each is
`NAME__TYPE` (`cl_module_world_position__Body`). One function written
in `#if` branches (an SSE2 and a plain C one) is one, not versions. A
`#generic` module's functions have versions too (`g.free()` and
`f.free()` for its two types). A `[T]` generic function has no versions,
but one can sit beside a plain function of its name (`[T] free([T]Grid
*g)` and `free(Tree *t)`): the plain one is for its first parameter's
type, the generic one for the rest, as receivers (`t.free()`,
`g.free()`) and as plain calls (`store.free(&t)`).

```c
// file: versions/world.c-l
#module world

struct Body { float x; };
struct Light { float x, brightness; };

float position(Body b) { return b.x; }
float position(Light l) { return l.x; }
void move(Body *b, float by) { b.x += by; }
void move(Light *l, float by) { l.x += by; }
```

```c
// file: versions/main.c-l
#include <stdio.h>
#import world

int main(void) {
    world.Body b = {1};
    world.Light l = {5, 100};
    b.move(2);
    l.move(-1);
    printf("%g %g\n", b.position(), l.position());
    return 0;
}
```
```output
3 4
```

## Generics

`[T, ...]` before a function, struct or typedef. Each use makes its own C
copy (`max__int`), typed with its types: no `void *`, no cost.

```c
#include <stdio.h>

[T] T max(T a, T b) { return a > b ? a : b; }
[K, V] struct pair { K key; V value; };
[T, n = 4] struct ring { T items[n]; size_t at; };    // n: a value, with a default
[T] typedef T *ptr_to;

[T, n] void put([T, n]ring *r, T x) { r.items[r.at++ % n] = x; }

[T] T first([T, int]pair *ps, size_t len) { return len ? ps[0].key : (T){0}; }

int main(void) {
    int m = max(3, 7);                       // T from the arguments
    double d = [double]max(2, 2.5);          // chosen, like a cast
    [const char *, int]pair p = {"age", 42};
    [int]ring r = {0};                       // n = 4
    [char, 2]ring small = {0};
    for (int i = 0; i < 6; i++) put(&r, i);
    put(&small, 'x');
    [int]ptr_to q = &m;
    printf("%d %g %s=%d %d %zu %zu %d\n", m, d, p.key, p.value, r.items[0],
           r.items.len, small.items.len, *q);
    printf("%s\n", first(&p, 1));
    return 0;
}
```
```output
7 2.5 age=42 4 4 2 7
age
```

- T is worked out from the arguments, from where the result goes
  (`int *p = mem.alloc(10);`, a field in a `{ }` list: `World w =
  {map.create_map(), 0};`), or from a receiver's other parameter
  (`l.push(zero())` with `[int]list.List l`). Inside a generic, `-x`,
  `c ? x : -x` and `c ? x : 0` with `x` a T are T.
  Whole numbers alone don't choose it when T has a default (or, inside
  a #generic module, the module's T): with `#generic T = double`,
  `point_mass(1, ...)` is the double one; `1.0f` keeps float.
- A type parameter can be a function: `[T, Less] ...` then `Less(&a, &b)`
  in the body, `[int, by_age]sort.sort(v)` at the use (each version calls
  it directly, inlinable). In GPU code too: `[S] vec.vec4 lit(gfx.Corner
  c, ...) { return pbr.light_surface(S(c), ...); }` drawn with
  `[wet]lit` (a material's surface with one lighting, no macro), `gpu.run(n,
  [square]apply, {...})`, passed on (`[F]inner(x)` inside `[F]outer`). Inside a #generic module, its own function by
  its plain name is its version for the module's types (`[Rod,
  rod_before]sort.sort(rods)`).
- A generic's body can call its T's module functions as receivers, a
  #generic module's too (`[M] ... (*m).get_ptr(&k)` with M a
  `[int, int]map.Map`: that map's version).
- With T a std/vec vector, `v * 2`, `v.x`, `v.yx` are the vector's; with T
  a pointer, `p.x` is `p->x`.

## Generic modules

`#generic T, ...` makes every item of the module that uses T generic.
Inside, the module's own types need no `[T]`; outside, write
`[int]stack.Stack`. Defaults allowed: `#generic T, SHRINK = 0`. When all
have defaults, the name alone is that version (std/bitset's
`#generic ALLOC = heap.Heap`: `bitset.Set` is `[heap.Heap]bitset.Set`).

```c
// file: generic_module/stack.c-l
#module stack
#generic T, CAP = 16

#include <stdio.h>

struct Stack { T items[CAP]; size_t len; };

bool push(Stack *s, T x) {
    if (s.len == CAP) return false;
    s.items[s.len++] = x;
    return true;
}

T pop(Stack *s, T empty = {0}) { return s.len ? s.items[--s.len] : empty; }
```

```c
// file: generic_module/main.c-l
#include <stdio.h>
#import stack

int main(void) {
    [int]stack.Stack a = {0};
    [double, 2]stack.Stack b = {0};
    a.push(1);
    a.push(2);
    b.push(0.5);
    b.push(1.5);
    bool full = !b.push(9.0);                // CAP 2: no room
    int top = a.pop();
    int next = a.pop();
    int none = a.pop(-1);                    // empty: the default given
    printf("%d %d %d %d %g\n", full, top, next, none, b.pop());
    return 0;
}
```
```output
1 2 1 -1 1.5
```

## Fields that cost nothing

A field whose type is an empty struct, a pointer to one, or an array a
generic value makes 0 long is left out of the struct in C. Use this for
optional parts chosen by a generic argument.

```c
#include <stdio.h>

struct none {};
struct Skin { int joints[4]; };

[X = none, n = 0] struct Vert { float pos[3]; float uv[n]; X extra; };

int main(void) {
    Vert v = {{1, 2, 3}};                    // C: { float pos[3]; }
    [Skin, 2]Vert s = {{1, 2, 3}, {0.5f, 0.5f}, {{1, 2, 3, 4}}};
    printf("%zu %zu %zu\n", sizeof v, sizeof s, v.uv.len);
    return 0;
}
```
```output
12 36 0
```

## Types and fields at compile time

`std/type` and `std/field` ask about types while compiling. An `if` on
them drops the branch that doesn't apply, so that branch only has to be
valid for the types that take it.

```c
#include <stdio.h>
#import std/type
#import std/field

struct point { int x; float y; const char *name; };

[T] void show(T *v) {
    field.ITER(*v, n, t, {
        if (type.kind(t, int)) printf("%s=%d ", #n, v.n);
        else if (type.kind(t, float)) printf("%s=%g ", #n, v.n);
        else if (type.kind(t, const char *)) printf("%s=%s ", #n, v.n);
    });
    printf("\n");
}

int main(void) {
    point p = {1, 2.5f, "a"};
    show(&p);
    printf("%d %d %d\n", type.kind(p, struct), type.kind(&p, *), type.kind(p.x, int));
    return 0;
}
```
```output
x=1 y=2.5 name=a 
1 1 1
```

`type.kind(x, T)`: exactly that type (const counts; a typedef is its own
type). `type.kind(x, struct)` / `union` / `enum` / `*` / `[]` / `[..]`: any of that
kind. `_Static_assert(0, "why")` in a branch a generic's copy keeps is
reported by clc at that use.

In `field.ITER`'s block `t` is a type like any other (`[t]list.List l`, `t[..]`),
and `defer`, `return`, `break` and `continue` work as they do around it.

`field.ITER_ENUM(E, c, { ... })` does the same for an enum's constants: `c` is
the constant, `#c` its name. `type.name(x)` is a type's own name as a string
(`"Point"` for `geo.Point`); as a default value it is each call's own. Both go
where a `str.Str` is wanted too.

```c
#include <stdio.h>
#import std/type
#import std/field
#import std/str

enum Kind { SUN, LAMP = 5, TORCH };
struct Light { Kind kind; float power; };

[E] const char *text_of(E v) {
    field.ITER_ENUM(E, c, { if (v == c) return #c; });
    return "?";
}

[E] bool from_text(str.Str s, E *out) {
    field.ITER_ENUM(E, c, { if (str.eq(s, #c)) { *out = c; return true; } });
    return false;
}

[T] void add(const T *x, const char *name = type.name(T)) { printf("%s, %zu bytes\n", name, sizeof *x); }

int main(void) {
    Light l = {LAMP, 2};
    printf("%s\n", text_of(l.kind));
    bool found = from_text("TORCH", &l.kind);
    printf("%d %d\n", found, (int)l.kind);
    add(&l);
    return 0;
}
```
```output
LAMP
1 6
Light, 8 bytes
```

The enum is one at the top of a file (not one declared inside a function), with
no `#if` in it. A `field.ITER` can't be inside another one's block: put the
inner one in a function, as `text_of` here.

## Macros

clc expands macros itself, so C-Like works inside them (`p.x` on a pointer,
slices, generics). `#macro ... #endmacro` is a macro over several lines with no
`\`. A block argument `{ ... }` keeps its commas. Macros in a module get its
prefix outside (`list.MAX`).

```c
#include <stdio.h>

#macro SWAP(T, a, b)
    do {
        T tmp = a; a = b; b = tmp;
    } while (0)
#endmacro

#macro EACH(n, i, code)
    for (int i = 0; i < (n); i++) {
        code
    }
#endmacro

#define LEN2(p) (p.x * p.x + p.y * p.y)      // works on a struct or a pointer

struct v2 { int x, y; };

int main(void) {
    int a = 1, b = 2;
    SWAP(int, a, b);
    v2 v = {3, 4};
    v2 *pv = &v;
    EACH(3, i, { printf("%d,", i); })
    printf(" %d %d %d %d\n", a, b, LEN2(v), LEN2(pv));
    return 0;
}
```
```output
0,1,2, 2 1 25 25
```

## `#if` and platforms

`#if` / `#ifdef` are worked out as the C compiler would (its predefined
macros, `-D`, headers). The C output keeps the `#if` lines, so one `.c`
file still builds on every platform; C-Like works inside every branch.
A type or function declared in several branches is, in code under the same
condition, that branch's own; elsewhere, the one the C compiler reads.

```c
#include <stdio.h>

#if defined(_WIN32)
const char *os(void) { return "windows"; }
#elif defined(__APPLE__)
const char *os(void) { return "macos"; }
#else
const char *os(void) { return "unix"; }
#endif

#ifndef LEVEL
#define LEVEL 1
#endif

int main(void) {
    printf("%s %d\n", os()[0] ? "ok" : "?", LEVEL);
    return 0;
}
```
```output
ok 1
```

`-DLEVEL=3` on the `clc` command line changes `LEVEL` (not a module's
macro: its C name is `cl_module_m_LEVEL`). `#define _GNU_SOURCE` (and the
like) before the first `#include` is moved to the very top of the C.

## C interop

| need | how |
|---|---|
| C headers, C libraries | `#include <x.h>` as usual; `-lfoo -L dir -I dir` to `clc` |
| a module's C name | `cl_module_<module>_<name>` (`cl_module_geo_make`; a folder's `/` is `_` too: two modules' names that meet, `ui`'s `font_ready` and `ui/font`'s `ready`, are clc's error) |
| a function of your own named like a C library one (`read`, `send`, `time`) | clc warns: it replaces the library's in the whole program. `static`, another name, or a module |
| use a module from C | `clc -emit-h geo.c-l` → `geo.h`; `clc -emit-c geo.c-l` → `geo.c` |
| C's name where a module has its own | `#import c` then `c.free(p)` |
| a module function C calls by its own name | `#import c` then `int c.b3_twice(int x) { ... }`: its C name is `b3_twice` (never made `static`) |
| a struct a C header names (`typedef struct Counter Counter;`) | define it in the module, `struct Counter { ... };`: it keeps its C name (it is the header's type) |
| a C header's macro-made template (`#define NAME ...` then `#include "verstable.h"`) | put the `#define`s and the `#include` in a C header of your own: a module's `#define` is `cl_module_m_NAME` in C |
| the type of a value | `typeof(l[0]) x = l[0];` (any expression, `typeof(b.all[0]) *p`, or a type, `typeof(int[..])`), in functions and generics (in a macro: `__typeof__`, for MSVC) |
| GNU C (labels as values, `asm`, `__attribute__`) | passes through to the C compiler |
| look at the GPU's code | `clc -print-spirv foo.c-l` |
| look at the C | `clc -emit-c foo.c-l` (or `-print-c`); `#line`s point at the `.c-l` |

## Names

clc doesn't check how names are written; these are the conventions.
Functions, variables, fields and modules: `lower_case`. Constants and
enum values: `UPPER_CASE`. Types start with a capital: one word, `Grid`;
several words, in your own code `Light_Type` (each word capitalized,
joined by `_`), in std `LightType` (std's style, kept so nothing
breaks). A std type always comes with its module (`gltf.LightType`), so
the two don't meet bare. A typedef of a function pointer ends in `_f`
(`Create_f`).

## Reserved names

`defer` is a keyword. Names starting with `cl_24926735146765970685_` are
clc's. `$` can't be part of a name. `#module`, `#import`, `#generic`,
`#macro` are directives.

## Gotchas and limits

- **Import what you name.** `list.List` in a file needs `#import std/list`
  in that file, even when another module imports it.
- **Receivers need a module.** `p.len2()` on a struct declared outside any
  module is C's error "has no member named len2". Put the type in a module.
- **A list's slice is a view.** A slice taken from a std list (or a copy of
  the list) is invalid after the list grows. Free lists with `l.free()`,
  never `free(l.ptr)`.
- **`{0}` is a one-item list** where a slice is wanted; an empty std list
  is `{}`.
- **Literal length.** `"abc"` as a slice has `len` 3; `char a[] = "abc"`
  and `"abc".len` are 4.
- **Nested functions can't see the outer locals** (pass them in). Not yet
  usable in GPU code.
- **`if (x) defer f();`** is an error (it would run at once): write
  `defer if (x) f();`.
- **Defaults through function pointers**: none (C pointers don't carry
  them).
- **`-D` doesn't reach module macros** (they are renamed).
- **A macro before a function's type** (`COLD Slot *f(...)`) may only give
  attributes and words like `inline`, in every `#if` branch that defines it.
- **A type declared inside a function** can be a slice's item or a generic's
  argument (`[Kind]list.List`), unless it uses a local variable or a generic's
  `T`, or is an enum declared together with a variable (`enum Kind { A } k;`):
  declare those at the top level.
- **A `static` list of lists** (or of structs with a slice in them) works in a
  plain function, not in a generic one: declare it at the top level there.
- **Errors**: some mistakes are reported by the C compiler on the generated
  C; `#line` points them at your `.c-l` line, but the wording is C's.
- Not decided yet: named arguments, closures (nested functions that use
  outer locals), importing single names (`#define PI math.PI_F` meanwhile).
