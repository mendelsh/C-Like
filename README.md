<h1><img src="docs/logo.svg" width="72" align="center" alt="">&nbsp; C-Like</h1>

C with a few more features. Valid C is valid C-Like: paste C in, use C
headers, move code over bit by bit. `clc` turns `.c-l` files into **one**
`.c` file and builds it with gcc, clang or MSVC. Tested on 64-bit Linux and
Windows; written for macOS too, but not tried there yet.

```sh
clc foo.c-l              # the program foo
clc -run foo.c-l args    # build with -O1 and run (plain clc foo.c-l: -O2)
clc -release foo.c-l     # for what you ship: the fastest code, slower to build
clc -emit-c foo.c-l      # only write foo.c
clc -checks foo.c-l      # bounds checks (slices, vectors) with file:line
```

Other options: `-emit-h` (a module as a `.h` for C), `-M dir` (where `#import`
looks), `-print-spirv` (the GPU's code), `-O2`, `-g`, `-Wall`,
`-DX=1`, `-lm`, ... (`clc` alone lists them). Plain and `-run` builds compile
each module apart and keep it (`~/.cache/clc/obj`): a rebuild reads and
compiles only what changed (nothing changed: it only links, 0.1 s). `-release` compiles the program as one C unit, so the C compiler
inlines across modules (clc itself runs ~20% faster that way).

## Build it

All it needs is a C compiler; clc is written in C-Like, and
`bootstrap/clc.c` is its C.

Linux (also the way to try macOS), in this folder:

```sh
make                          # build/clc
export PATH=$PWD/build:$PATH  # so that clc is found (to keep it: in ~/.bashrc, with this folder's whole path)
clc -run examples/hello.c-l
make test                     # all the tests (some minutes)
```

Windows, with MSVC (in the "x64 Native Tools Command Prompt"), or with
gcc or clang:

```bat
mkdir build
cl /std:c11 /O2 /w /Fobuild\ /Fe:build\clc.exe bootstrap\clc.c
gcc -std=c11 -O2 -w -o build\clc.exe bootstrap\clc.c
set CC=gcc
build\clc -run examples\hello.c-l
```

(One of the two compile lines; `set CC` names the compiler clc then uses:
`cl`, `gcc` or `clang`.) Keep `build/` in this folder: clc finds `std/` beside
it. Programs with GPU code need nothing more to build, and Vulkan (it comes
with the graphics driver) to run.

**New here? Read [docs/start.md](docs/start.md) first**:
the language in one page, then [docs/language.md](docs/language.md) (every
feature, gotchas), [docs/std.md](docs/std.md) (the library),
[docs/gpu.md](docs/gpu.md) (the GPU), [docs/gfx.md](docs/gfx.md) (3D) and
[docs/app.md](docs/app.md) (layout, building, a complete program). Every
example in `docs/` is built and run by `docs/check.sh`. This file is the
short syntax sheet.

## In an editor

`clc -lsp` is a language server: errors while you type, hover, go to
definition, completion. For the Zed editor there is an extension with colors
too: `make zed`, then `zed: install dev extension` in Zed, with `build/zed`.
More about both: [docs/editor.md](docs/editor.md).

## Modules

```c
// bitset.c-l
#module bitset

typedef uint64_t t;
void set(t *b, int pos) { *b |= (t)1 << pos; }
static int helper(void) { ... }       // static: private to the module
static {                              // everything in here is private
    int other(void) { ... }
}
```

```c
// main.c-l
#import bitset                        // bitset.c-l next to this file, or a bitset/ folder
#import std/list                      // std: clc's own library
#import util/net as n                 // a path; n.get(...)
#import std/vec as _                  // no prefix: vec3, dot(...)
#import c                             // c.free is C's free (when a module has its own free)

bitset.t b = 0;
bitset.set(&b, 3);
```

- Outside a module every top-level name has its prefix (`bitset.set`,
  `bitset.t`, `bitset.MAX`), so modules never clash. In C: `cl_module_bitset_set`.
- A folder is one module: every `.c-l` file in it starts with `#module name`.
- Order doesn't matter: use functions and types before they're written, no prototypes.
- Functions outside a module are plain C functions.

## Calling module functions

```c
bitset.set(&b, 3);      // a normal call
b.set(3);               // receiver: & or * added as needed (b, &b, *pp)
b $with 3               // operator: 2 parameters infix, 1 prefix ($lsb b)
```

- `.` works on pointers too, through any number of them (`p.x` is `p->x`,
  `pp.x` is `(*pp)->x`); `->` still works.
- `l.push(5)` as a statement, with `push` returning its first parameter, is `l = push(l, 5)`.
- Functions of one name in a module, told apart by the first parameter's type (`position(Body b)`, `position(Light l)`): called on a value, `b.position()`; the value's type chooses. A `[T]` generic one can sit beside a plain one (`[T] free([T]Grid *)`, `free(Tree *)`): the plain one for its type, the generic for the rest.
- No overloading: one name, one function.

## Default parameters, `{ }` from where it goes

```c
list make(size_t cap = 8) { ... }      // make() is make(8); only trailing ones

point p = {3, 4};
draw({1, 2});                          // a { } takes its parameter's type
p = {5, 6};
return {x, y};                         // the function's return type
```

## Generics

```c
[T] T max(T a, T b) { return a > b ? a : b; }
[K, V] struct record { K key; V value; };
[T] typedef T *ptr_to;
[T, n = 4] struct fixed { T items[n]; };     // n is a value; defaults allowed

int m = max(a, b);                  // T from the arguments
long l = [long]max(i, j);           // or chosen, like a cast
[int, char *]record r = {3, "hi"};
[double, 8]fixed f;
int *p = mem.alloc(10);             // or from where the result goes (10 ints)
l.push(zero());                     // also a parameter: T of zero from l
```

A whole module can be generic:

```c
#module list
#generic T, SHRINK = 0              // users write [int]list.List, [int, SHRINK = 4]list.List
#generic ALLOC = heap.Heap          // (all with defaults: bitset.Set alone is [heap.Heap]bitset.Set)
```

Each version is its own C copy (`max__int`), typed with its types: with T a
std/vec vector, `v * 2`, `v.x`, `v.yx` are the vector's; with T a pointer,
`p.x` is `p->x`. `std/type` and `std/field` ask about T: its kind and name, its
fields, an enum's constants (std/hash's `of` / `eq`
and std/sort's `cmp` for any type are written on them).

Fields that cost nothing when they aren't used:

```c
struct none {};                             // a struct with no fields
[X = none, n = 0] struct Vert { float pos[3]; float uv[n]; X extra; };
Vert v;                     // C: { float pos[3]; }: uv (0 long) and extra are left out
[Skin, 2]Vert s;            // C: { float pos[3]; float uv[2]; Skin extra; }
v.uv.len;                   // 0 (v.uv: NULL); a { } list leaves their items out
```

A field that is an empty struct, a pointer to one (`heap *alloc`: NULL) or an
array a generic's value makes 0 long is left out of its struct (also in a plain
struct); `if (type.kind(X, Skin)) ... v.extra ...` is then only there where it is.

## Arrays: the type before the name

```c
int[4] a, b;                // both arrays of 4 (C's int a[4], b[4] works too)
int[] c = {5, 6, 7};        // 3, from its items
int[2][3] g;                // 2 arrays of 3 (C: int g[2][3]); int[3] g[2]: an error
int[4] *p;  int *[4] q;     // a pointer to an array of 4; 4 pointers
a.len; g[0].len; x.xyz.len  // a constant (sizeof / sizeof): nothing stored, fields too
int total(int[4] a);        // a.len is 4; a call must pass an array of at least 4
                            // (a pointer or a slice: an error); int a[4] is C's: no .len
```

## Slices

```c
int[..] s = {1, 5, 9};      // a pointer and a length: s.ptr, s.len (int s[..] too)
int sum(const int v[..]);   // arrays, strings, lists and { } pass as they are
s[1]; s[1..3]; s[2..]; s[..n];
char t[..] = "abc";          // not const: a writable copy of the string
```

## New operators

```c
x <<< 3, x >>> 3            // rotate (any integer type, in its own size)
a ^^ b                      // a to the power b: exact integers; floats as exact as known
v @ w, m @ v, a @ b         // dot product, matrix product, two quaternions' product (std/vec)
```

`^^` is tighter than `*` and right to left: `-x ^^ 2` is `-(x ^^ 2)`.
Compound forms too: `<<<=`, `>>>=`, `^^=`, `@=`.

## defer

```c
FILE *f = fopen(path, "r");
if (!f) return false;
defer fclose(f);            // runs whenever this { } is left: end, return, break, continue, goto
defer { a.free(); b.free(); }
```

Last one first. `return x` reads `x` before the defers run. No cost: the
code is copied to each exit.

## Nested functions

```c
int sum_digits(const char *s) {
    int digit(char c) { return c >= '0' && c <= '9' ? c - '0' : -1; }
    ...  digit(*s) ...      // only this block sees digit (from its line on)
}
```

A plain function with a private name: nested ones too, itself (recursion),
a C function pointer (`qsort(a, n, 4, cmp)`). It sees its own names and the
file's top-level ones, not the outer function's locals (an error: pass them
as arguments). Default values too; inside a generic it uses T (one copy per
copy of the generic). No cost: in C a `static` function of its own. Not yet:
on the GPU.

## Macros

```c
#macro SWAP(T, a, b)        // several lines, no \
    do {
        T t = a; a = b; b = t;
    } while (0)
#endmacro
#define MAX 8               // in a module: list.MAX outside it
```

clc expands macros itself, so C-Like works inside them. `#if` / `#ifdef`
are worked out like the C compiler does (its own macros, `-D`, headers).

## Vectors and matrices (std/vec)

```c
#import std/vec as _

vec3 v = {1, 2, 3};             // float; also [double]vec3, [int]vec4, vec2
mat4 m = identity();            // column-major: m[i] is a column
vec3 w = v * 2 + v;             // item by item: + - * / (and % & | ^ << >> on ints)
float d = v @ w;                // dot product; m @ v is the matrix product
v.xy = w.zx;                    // swizzles, read and written
bool same = v == w;             // the whole value; < > are errors: less(a, b)
length(v), normalize(v), cross(v, w), mix(a, b, t), clamp(v, 0, 1)
```

Plain C layout (vec3 is 12 bytes), so it goes to C libraries and GPU buffers.

## Standard library (std/)

```c
#include <stdio.h>
#import std/list
#import std/map
#import std/str

int main(void) {
    [int]list.List squares = {};           // a list of ints; {} is an empty one
    defer squares.free();
    for (int i = 1; i <= 5; i++) squares.push(i * i);
    printf("%zu squares, the last is %d\n", squares.len, squares[4]);

    [str.Str, int]map.Map *ages = map.create_map();   // from a name to a number
    defer ages.free();
    str.Str name = "ada";
    int age = 36;
    ages.add(&name, &age);
    int *found = ages.at(&name);           // NULL if it isn't there
    if (found) printf("ada is %d\n", *found);
    return 0;
}
```

`#import std/NAME` brings a module in, and everything it makes is freed with
`x.free()`. Each name below leads to its page, with all its functions and
an example. The comment at the top of each file in `std/` has the details.

**Lists, maps, sorting**

| module | what it's for |
|---|---|
| [`list`](docs/std.md#list) | a growing array |
| [`map`](docs/std.md#map) | find a value by its key, fast |
| [`stable_list`](docs/std.md#stable_list), [`stable_map`](docs/std.md#stable_map) | the same, but items never move, so pointers to them stay good |
| [`sort`](docs/std.md#sort-and-hash), [`hash`](docs/std.md#sort-and-hash) | sort, search, compare and hash any type |
| [`bitset`](docs/std.md#bitset-ids-slab-lifo-frame), [`ids`](docs/std.md#bitset-ids-slab-lifo-frame) | a set of small numbers; numbers handed out and taken back |

**Text and files**

| module | what it's for |
|---|---|
| [`str`](docs/std.md#str) | find, cut, trim and build text |
| [`file`](docs/std.md#file) | read and write files, make folders |
| [`watch`](docs/std.md#watch) | know when a file in a folder changes |
| [`process`](docs/std.md#process) | start another program, read what it writes, end it |
| [`json`](docs/std.md#json) | read and write JSON |
| `zlib`, `sha256` | unpack zlib data; SHA-256 |

**Memory**

| module | what it's for |
|---|---|
| [`mem`](docs/std.md#mem) | `malloc` and `memcpy` that know the type |
| [`arena`, `heap`, `fixed`](docs/std.md#allocators) | choose where a list or map takes its memory from |
| [`slab`, `lifo`, `frame`](docs/std.md#bitset-ids-slab-lifo-frame) | very fast memory for special cases |

**Numbers**

| module | what it's for |
|---|---|
| [`math`](docs/std.md#math-bits-time-random), [`bits`](docs/std.md#math-bits-time-random) | `sqrt`, `sin`, `min`, ... for every number type; bit tricks |
| [`vec`](docs/std.md#vec) | vectors, matrices, rotations |
| [`random`](docs/std.md#math-bits-time-random), [`time`](docs/std.md#math-bits-time-random) | random numbers; a clock |
| [`simd`](docs/std.md#simd), `simd8` | four or eight numbers at once |
| [`ode`](docs/std.md#ode) | move something through time, step by step |

**Threads and network**

| module | what it's for |
|---|---|
| [`thread`](docs/std.md#thread), `atomic` | threads, locks, a pool of workers |
| [`net`](docs/std.md#net) | TCP and UDP |
| [`crypto`](docs/std.md#crypto) | encrypt, sign, agree on a key (`x25519`, `ed25519`, `aead`; `mlkem`, `mldsa` against quantum computers) |

**Windows, sound, input**

| module | what it's for |
|---|---|
| [`window`](docs/std.md#window) | a window, its keys and mouse |
| [`ui`](docs/std.md#ui) | buttons, sliders, menus, panels |
| [`dialog`](docs/std.md#dialog) | the system's "open file" and "save" windows |
| [`gamepad`](docs/std.md#gamepad) | gamepads |
| [`audio`](docs/std.md#audio) | play and mix sound |

**GPU and 3D**

| module | what it's for |
|---|---|
| [`gpu`](docs/gpu.md) | run your functions on the GPU, draw |
| [`gfx`](docs/gfx.md) | meshes, cameras; `gfx/light`, `gfx/pbr`, `gfx/post`: light, shadows, effects |
| [`gltf`, `gfx/model`](docs/gfx.md#gltf-and-gfxmodel-3d-models) | load 3D models and draw them |
| [`gfx/font`](docs/gfx.md#text), [`truetype`](docs/std.md#truetype) | text in any font |
| [`image`, `bc`, `ktx`, `mesh`](docs/std.md#image-bc-ktx-mesh) | pictures, compressed textures, simpler meshes |
| [`land`](docs/std.md#land), [`pieces`](docs/std.md#pieces), [`gfx/terrain`](docs/gfx.md#gfxterrain-a-land-drawn), [`gfx/stream`](docs/gfx.md#gfxstream-more-textures-than-fit-in-memory) | worlds larger than memory |

**Physics**

| module | what it's for |
|---|---|
| [`physics/rigid`](docs/std.md#physicsrigid) | solid things that fall, stack, roll and bounce |
| [`physics/soft`](docs/std.md#physicssoft) | cloth, ropes, jelly |
| [`physics/fluid`](docs/std.md#physicsfluid) | water |
| [`physics/articulated`](docs/std.md#physicsarticulated) | robots, chains, pendulums |
| [`physics/exact`](docs/std.md#physicsexact) | billiards and the like, very accurate |
| [`physics/particles`](docs/std.md#physicsparticles) | gravity between many bodies, springs |
| [`physics/ground`](docs/std.md#physicsground) | a `land` that things can stand on |
| [`physics/scene`](docs/std.md#physicsscene) | several of these together |
| [`physics/collision`](docs/std.md#physicscollision), [`physics/space`](docs/std.md#physicsspace) | what touches what, what is near what |

**About types**: [`type` and `field`](docs/language.md#types-and-fields-at-compile-time)
ask questions about a type while the program is built.

## Reserved

`defer` is a keyword. Names starting `cl_24926735146765970685_` are
clc's. `bool`, `true`, `false` and the `<stdint.h>` / `<stddef.h>` names are
always there (never `#include` them), and so are `alignof` / `alignas` and
`thread_local` (C23's words).
A struct, union or enum tag is a type name too: `struct point {...};` then
`point p;`.

## GPU

An ordinary function can run on the GPU, once for each item:

```c
#include <stdio.h>
#import std/gpu

void add(size_t i, const float a[..], const float b[..], float out[..]) {
    out[i] = a[i] + b[i];
}

int main(void) {
    defer gpu.close();
    float a[4] = {1, 2, 3, 4}, b[4] = {10, 20, 30, 40}, out[4];

    if (gpu.run(4, add, {gpu.INDEX, a, b, out})) {
        printf("%g %g %g %g\n", out[0], out[1], out[2], out[3]);   // 11 22 33 44
    } else {
        printf("no GPU: %s\n", gpu.why());
    }
    return 0;
}
```

`gpu.INDEX` stands for the item's number. clc writes the GPU's code and
copies the arrays there and back.

Drawing works the same way: one function places the corners, another gives
each pixel its color. `std/gfx` adds meshes, cameras, light and models.

**[docs/gpu.md](docs/gpu.md)** goes through it step by step, from this
example to 3D in a window; [docs/gfx.md](docs/gfx.md) goes on with light,
shadows and models. Whole programs are in `examples/`: start with
`triangle.c-l`, then `window.c-l`.

## License

MIT: [LICENSE](LICENSE). Some modules of `std/` hold other people's work,
under licenses of the same kind: [THIRD_PARTY.md](THIRD_PARTY.md) lists them,
and what to put with a program you ship.

## Thanks

C-Like stands on other people's work. Thank you to:

- **Erin Catto** for [Box3D](https://github.com/erincatto/box3d), the heart of
  the rigid body physics, and **Dirk Gregorius** and **Cairn Overturf** for
  their parts in it
- **David Reid** for [miniaudio](https://github.com/mackron/miniaudio), which
  plays the sound
- **Sean Barrett** for [stb_truetype](https://github.com/nothings/stb), which
  reads the fonts
- the **HACL\*** team at INRIA, CMU and Microsoft for
  [verified cryptography](https://github.com/hacl-star/hacl-star), and the
  authors of [mlkem-native](https://github.com/pq-code-package/mlkem-native) and
  [mldsa-native](https://github.com/pq-code-package/mldsa-native)
- **Nicolas De Carli** for [rapidhash](https://github.com/Nicoshev/rapidhash)
  and **Wang Yi** for wyhash, which it comes from
- **David Blackman** and **Sebastiano Vigna** for the
  [xoshiro](https://prng.di.unimi.it) random numbers
- **AMD** for FSR, **Timothy Lottes** for FXAA, **Brian Karis** for his
  shading formulas, and **Troy Sobotka**, **Benjamin Wrensch**, **Krzysztof
  Narkowicz** and **Khronos** for the tone maps
- the people behind **F14**, whose design `std/map` follows

What each of them made, and its license: [THIRD_PARTY.md](THIRD_PARTY.md).
