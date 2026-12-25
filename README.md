# c-like

C with a few more features. Valid C is valid c-like: paste C in, use C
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
looks), `-print-glsl` (each `gpu.run`'s function as GLSL), `-O2`, `-g`, `-Wall`,
`-DX=1`, `-lm`, ... (`clc` alone lists them). Plain and `-run` builds compile
each module apart and keep it (`~/.cache/clc/obj`): a rebuild reads and
compiles only what changed (nothing changed: it only links, 0.1 s). `-release` compiles the program as one C unit, so the C compiler
inlines across modules (clc itself runs ~20% faster that way).

## Build it

All it needs is a C compiler; clc is written in c-like, and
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
it. Programs with GPU code also need `glslc` to build (Ubuntu: `sudo apt
install glslc`; Windows: the Vulkan SDK) and Vulkan to run.

**New here? Read [docs/start.md](docs/start.md) first**:
the language in one page, then [docs/language.md](docs/language.md) (every
feature, gotchas), [docs/std.md](docs/std.md) (the library) and
[docs/app.md](docs/app.md) (layout, building, a complete program). Every
example in `docs/` is built and run by `docs/check.sh`. This file is the
short syntax sheet.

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
`p.x` is `p->x`. `std/type` and `std/field` ask about T (std/hash's `of` / `eq`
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
v @ w, m @ v, a @ b         // dot product, matrix product (std/vec)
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

clc expands macros itself, so c-like works inside them. `#if` / `#ifdef`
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

| module | what |
|---|---|
| `list` | growing array, also a slice: `l.push(x)`, `l[i]`, `l.len`, `l.free()` |
| `stable_list` | growing list whose items never move: `l.at(i)` stays good |
| `map` | fast hash map: `[K, V]map.Map`; `m.at(&k)` is good until the next `add` / `insert` (pairs move when it grows) |
| `stable_map` | the same, but pairs never move: `m.at(&k)` stays good until `k` is removed |
| `str` | `str.Str` (a `const char[..]`), `str.Buf` (a char list): find, cut, trim, to_int, add, ... |
| `mem` | typed memory: `int *a = mem.alloc(10)` (10 ints), zero, grow, copy, move, same, swap, free; `alloc_aligned(n, align)` / `free_aligned`; `wipe` (kept by the compiler: secrets), `uint32_t w = mem.load(p)` / `store` (any address), `*_bytes` |
| `heap`, `arena`, `fixed` | allocators: `[int, ALLOC = arena.Arena]list.List` |
| `bitset`, `ids`, `slab`, `lifo`, `frame` | `bitset.Set` (`set`, `get`, `clear`, `merge`, `count`), `ids.Pool` (`take`, `put`), `slab.Slab` (one size: `take`, `put`), `lifo.Stack` (`push`, `pop`), `frame.Frame` (by value: `bump`; `sync` between steps); each `[ALLOC = ...]` |
| `hash` | `hash.of(&x)`, `hash.eq(&a, &b)` for any type (field by field; a union: a compile error) |
| `sort` | `sort.sort(a)` (any type, or your own order), is_sorted, lower, find |
| `math` | abs, min, max, floor, ceil, round, trunc, sqrt for every number type; sin, cos, tan, asin, acos, atan, atan2, sinh, cosh, tanh, exp, exp2, log, log2; `PI_F`, `PI_D` (no plain PI) |
| `bits` | lsb, msb, count, is_pow2, next_pow2, swap |
| `thread` | `thread.Thread t = thread.start(f, &arg)` (`f` takes a pointer of any type), `t.join()`; `thread.Mutex m = {}` (`lock`, `unlock`, `try_lock`), `thread.Cond` (`wait(&m)`, `wait_for(&m, s)`, `signal`, `broadcast`), `thread.Once` (`o.run(f)`), `static thread_local int x;` (each thread its own: C23's word, built in), `cpus()`, `sleep(s)`, `yield()`, `id()`; `thread.Semaphore` (`acquire`, `release`); `thread.Pool *p = thread.pool(workers, capacity)` (`p.add(f, ctx)`, `p.finish(t)`, `p.reset()`, `p.parallel_for(n, min, fn, ctx)`, `p.free()`), `thread.blocks(n, min, workers, fn, ctx)` (`b.tasks()`, `b.work(i)`); pthreads, or Windows' own |
| `net` | `net.Socket s = net.tcp_connect(host, port)` (`s.ok`; `net.why()`), `net.tcp_listen(host, port)` (`""`: every address; port 0: a free one) and `l.accept()`, `s.send(data)`, `char got[..] = s.recv(buf)` (empty: `s.status` `net.CLOSED`, `AGAIN`, `FAILED`), `net.udp_open(host, port)`, `u.send_to(addr, data)`, `u.recv_from(buf, &from)`, `net.addr(ip, port)`, `net.resolve(host, port, out)`, `a.text(buf)`, `a.port()`, options (`set_blocking`, `timeout`, `no_delay`, `broadcast`, `join_group`, `close_send`), `net.Poll p = {}` (`p.add(s, net.READ)`, `p.wait(seconds)`, `p.items[i].got`); IPv4 and IPv6; Windows: ws2_32 loaded at run time |
| `atomic` | add, sub, min, max, and, or, xor, swap, compare_swap, load, store: `atomic.add(&count, 1)` (threads; GPU code too) |
| `vec` | vectors and matrices; `translate`, `scale`, `rotate(axis, a)`, `look_at`, `perspective`, `perspective_reversed` (reverse-Z), `ortho` (mat4); `vec.quat` (`quat_axis`, `quat_angles`, `quat_mul`, `quat_inv_mul`, `quat_rotate`, `quat_inv_rotate`, `quat_conj`, `quat_normalize`, `quat_mat3`, `quat_mat4`, `nlerp`, `slerp`); `vec.transform {p, q}` (`transform_point`, `transform_inv_point`, `transform_mul`, `transform_inv_mul`, `transform_inverse`) |
| `simd` | four floats at once, the same numbers on SSE2, NEON and plain C: `simd.f32x4` (`load`, `mul_add`, `lt`, `blend`, ...), `f32x3` (one 3D vector), `vec3x4` (four, as lanes) |
| `file`, `time`, `sha256` | files (`file.read_all`, `f.read(buf)`, `f.seek(at)`, `f.size()`), a monotonic clock, SHA-256 |
| `truetype` | fonts (stb_truetype; for fonts you ship, not ones from strangers): `truetype.Font *f = truetype.load(path)`, `f.glyph(cp, px)`, `f.kern(a, b, px)`, `f.width(s, px)`, `f.render(cp, px, out, stride)`, color letters: `f.colored(cp)`, `f.render_color(...)`, `truetype.emoji()` |
| `ui` | an immediate-mode GUI: `ui.Ui u = ui.make(&face)`; each frame `u.begin(screen, ui.input(win))`, `if (u.panel("Inspector")) { if (u.button("Save")) ...; u.slider("speed", &v, 0, 10); u.field("name", &buf); u.panel_end(); }`, `u.end(win)`; `u.menu_bar()`, `u.menu("File")`, `u.item("Open", "Ctrl+O")`, `u.menu_end()`, `u.combo(s, &i, names)`, `u.context(s)`, `u.tooltip(s)`; `u.dock_space()` (panels dragged into places, tabs, split bars), `u.layout_save(&buf)` / `layout_load(s)`; `u.tabs(s)`, `u.tab(s)`, `u.tabs_end()`; `u.text_area(s, &buf, lines)`, selection in fields; `u.drag_source("kind", &v, label)`, `u.drop_target("kind", &v)`; a game's menu: `u.keyboard = true` (arrows, Enter), `u.choose(s)`, `u.area("menu", x, y, w)` ... `u.panel_end()` (no frame), `u.push_face(&big)` / `u.pop_face()`, `u.fade = 0.5f`, `u.gradient(x0, y0, x1, y1, from, to)` |
| `dialog` | the system's file dialogs, the program going on meanwhile: `dialog.Dialog *d = dialog.open({.title = "Open", .kinds = kinds, .many = true, .win = win})` (`dialog.Kind kinds[1] = {{"Pictures", "*.png *.jpg"}}`), `dialog.save({.name = "a.map"})`, `dialog.folder()`; each frame `if (d && d.done())`: `d.paths` (none: cancelled), `d.close()`; NULL: `dialog.why()` |
| `gamepad` | gamepads (Xbox, PlayStation, Switch, most others): `gamepad.Pads *pads = gamepad.open()`, each frame `pads.next()`, `gamepad.Pad *p = pads.first()` (NULL: none; or `pads.pad[k]`, `.connected`), `p.left.x`, `p.right.y` (-1 .. 1, up +), `p.right_trigger`, `p.pressed(gamepad.A)`, `p.held(gamepad.LB)`, `p.rumble(0.6f, 0.2f, 0.15f)`; buttons named by their place on an Xbox pad; no window needed; `examples/gamepad.c-l` |
| `gfx/font` | TrueType text: `font.Face face = font.face(f, 18)`, `face.write(screen, x, y, "text", color)`, `face.width(s)`, `face.fallback(truetype.emoji())` (letters it hasn't: emoji in color) |
| `watch` | a folder's changes, asked for once a frame: `watch.Watch *w = watch.open("scripts")`, `while (w.next(&c))` (`c.kind` `watch.ADDED`, `CHANGED`, `REMOVED`, `LOST`; `c.path`), `w.close()` |
| `physics/collision` | shapes and how they meet (Box3D's, any solver): `collision.Sphere`, `Capsule`, `HullData` (`create_hull`, `make_box_hull`), `MeshData`, `HeightFieldData`, `CompoundData`; `compute_X_mass`, `compute_X_box`, `ray_cast_X`, `shape_cast_X`, `overlap_X`; `shape_distance` (GJK), `time_of_impact`; `collide_spheres`, `collide_hulls`, ... (a `LocalManifold`); memory: `physics/collision/counted` |
| `simd8` | std/simd's operations eight wide (AVX2 on x64: gcc, clang, MSVC; each function `__attribute__((target("avx2")))`, nothing on MSVC: call from code marked the same; plain C elsewhere, the same bits): `f32x8`, `vec3x8` |
| `physics/articulated` | bodies in a tree, reduced coordinates (Featherstone: ABA, RNEA, CRBA; double or float): `articulated.Tree t = articulated.tree(g)`, `t.add(parent, articulated.REVOLUTE / PRISMATIC / SPHERICAL / FREE, axis, articulated.at(p), articulated.point_mass(m, c))`, `y = t.state()`, `t.step(y, dt)` (rk4), `t.advance(y, t0, t1, rtol)` (rk45), `t.energy(y)`, `t.momentum`, `t.place(y, i)`; `t.spring(i, k, rest)`, `t.drive(i, {.target, .speed, .kp, .kd, .max})`, `t.limit(i, lo, hi, restitution)` (hard, met at its time), `t.limit_push(i)`; `t.push_at(y, i, point, force, tau)` (a force on a link as joint forces); contact: `t.wall(point, normal, friction, restitution)`, `t.ball(i, center, r, friction, restitution)`, `t.box(i, half, ...)` (its corners), `t.contact_push(s)`, `t.touching(s)`; loops: `t.join(a, pa, b, pb)` (b -1: the world) |
| `physics/exact` | balls, boxes and walls, accurately (double; each impact at its time, Newton's law, the exact friction cone, to a tolerance): `exact.World w = exact.world(g)`, `w.ball(at, r, m)`, `w.box(at, half, m)`, `w.wall(point, normal)`, `w.bodies[b].restitution`, `.friction`, `.q`, `w.advance(t)`, `w.energy()`, `w.momentum()` |
| `physics/fluid` | liquids (SPH; float, or `[double]`): `fluid.Fluid f = fluid.new(g, spacing)`, `f.box(lo, hi)` (a tank of fixed particles), `f.block(lo, hi)` (water), `f.step(dt)` (substeps for the speed of sound), `f.particles[i].x`, `.v`, `.density`, `.pressure`; `f.density`, `f.sound`, `f.viscosity`; `f.momentum()`, `f.energy()`; bodies in it: `k = f.box_shell(half)` / `f.ball_shell(r)` / `f.shell(points)`, `f.move_shell(k, at, rot, vel, spin)`, `f.shells[k].force`, `.torque`; on the GPU: `fluid.Gpu g = {}`, `g.start(&f)`, `g.steps(n, dt)`, `g.submit(dt)` / `g.wait()` (not waiting), `g.load()`, `g.free()` |
| `physics/particles` | forces into your acceleration array: `particles.nbody(a, x, m, G, soft, threads)` (exact, n², threads), `nbody_gpu(a, x, m, G, soft)` (false: no GPU), `nbody_tree(a, x, m, G, soft, theta)` (Barnes-Hut, n log n), `[vec.vec3, float]particles.GpuNbody g` (kept on the GPU: `g.start(x, v, m, G, soft)`, `g.steps(n, dt)`, `g.load()`, `g.store()`, `g.free()`), `uniform(a, g)`, `drag(a, v, k)`, `springs(a, x, v, m, s)` (`particles.Spring {i, j, rest, k, damp}`), `clear(a)`; `kinetic`, `potential`, `momentum`, `center` |
| `physics/rigid` | rigid bodies in 3D on Box3D (vendored, MIT), its API in c-like names on handles: `rigid.World w = rigid.new_world(gravity, threads)`, `rigid.Body b = w.add(rigid.solid(rigid.ball(r) / cuboid(half) / pill(half_length, r) / convex(hull), pos, mass))` (mass 0: static), `w.hinge(a, b, anchor, axis)`, `ball_joint`, `weld`, `w.step(dt)`, `w.destroy()`; `b.position()`, `rotation()`, `linear_velocity()`, `set_transform`, `apply_force`, ...; `w.create_body(&def)`, `b.create_hull_shape(&def, &hull)`, `w.create_revolute_joint(&def)` (`j.set_spring_hertz(5)`), queries, events, recording; `w.enable_gpu(true)` (the solver on the GPU, opt-in) |
| `physics/scene` | the solvers together: `scene.Scene s = scene.new(gravity, threads)` (`s.rigid`: a rigid.World), `int k = s.tree(&tree, &y)` (an articulated tree), `s.shape(k, link, rigid.cuboid(half), at)` (a link's shape in the rigid world: it follows the link; the rigid bodies' pushes go back to the joints), `int j = s.soft(&world)` (a soft world), `s.couple(j, body, rigid.cuboid(half))` (a rigid body its points meet, both ways), `s.step(dt)`, `s.free()` |
| `physics/soft` | soft bodies (XPBD; float, or `[double]`): `soft.World s = soft.world(g)`, `s.point(x, mass)` (0: pinned), `s.rod(i, j, compliance)`, `s.tet(i, j, k, l, c)`, `s.wall(point, normal, friction)`; colliders `k = s.ball(center, r, friction)`, `s.capsule(center, half_length, r, friction)`, `s.box(center, half, friction)`, `s.move(k, at, rot, vel, spin)`, `s.colliders[k].force`, `.torque` (the points' push), `.inv_mass`, `.inv_inertia` (0: moved as told; else pushed back within the step); `s.rope`, `s.cloth`, `s.jelly`; cloth: `s.bend(first, n, m, c)`, `s.air`, `s.wind`, `s.tri(i, j, k)`, `s.self_radius`, `s.tether(i, anchor)`, `s.tether_all(first, count)`; `s.step(dt)` (`s.substeps`: 20), `s.points[i].x`, `.v`, `.damping`; `s.damping`, `s.thickness`, `s.max_speed`; `s.energy()`, `s.volume()` |
| `physics/space` | which points are near which: `[vec.vec3]space.Grid g = {}`, `g.build(pts, cell)` (O(n), each step), `g.near(p, r, &found)`, `g.pairs(r, &pairs)` (`space.Pair {a, b}`); `space.Box {lo, hi}` (`merge`, `transform`, `overlaps`, `area`, ...), `space.Ray`; `physics/space/bvh`: `bvh.Tree t = bvh.create(n)`, `t.add(box, category, data)`, `t.move(id, box)`, `t.query(box, mask, all, fn, ctx)`, `t.ray_cast(&ray, ...)` |
| `ode` | stepping through time, state in your arrays (float, double, vec): motion `ode.verlet(&w, c, f, x, v, t, dt)` (also `euler`, `yoshida4`), `y' = f(t, y)`: `ode.rk4(&w, c, f, y, t, dt)`, `ode.rk45(&w, c, f, y, t, t_to, rtol, atol)` (error control); `[V]ode.Work w = {}` (`w.free()`, `w.forget()`, `w.evals`) |
| `random` | `random.Rand r = random.seeded(42)` (fast; also `fresh()`), `secure()` (ChaCha20), `paranoid()` (every entropy, each call): `r.u64()`, `r.f64()`, `r.range(1, 6)`, `r.below(n)`, `r.shuffle(a)`, `r.bytes(buf)` |
| `type` | questions answered at compile time: `type.kind(x, char *)` (exactly: a typedef that renames is its own type, `[int]pair` isn't `[double]pair`), `type.kind(T, struct)` (any struct; union, enum, `*`, `[]`, `[..]`); an `if` on them leaves out the branch that can't run; `_Static_assert(0, "why")` in the branch a generic's copy takes is clc's error at that use |
| `field` | `field.ITER(*x, n, t, { ... x.n ... #n ... t ... })`: the block once per field (n its name, `#n` as a string, t its type); `field.name(n, at)`: is it the field named at |
| `audio` | sound (miniaudio, vendored): `audio.Device *dev = audio.open()` (`defer dev.close()`; NULL: `audio.why()`), `dev.play("click.wav")`, `audio.Sound *s = dev.sound(path, stream)` (`s.start(fade)`, `stop(fade)`, `loop`, `volume`, `pitch`, `pan`, `at(pos)`: 3D, `range`, `seek`, `playing()`, `free()`), `dev.listener(pos, forward)`, `dev.master(v)`, `dev.pause(b)`; your samples: `audio.open(fill, user)` (`fill(dev, float out[..])` on the audio thread: quick, no waiting); `audio.Clip c = audio.load(path, rate, channels)` (WAV, FLAC, MP3 to floats), `audio.read(bytes)`, `dev.clip_sound(&c)`; no speakers: `audio.mixer(rate, channels)`, `dev.mix(out)`; `audio.silent_devices(true)` |
| `image` | pictures (`uint32_t` pixels, 0xAABBGGRR): `image.load(path, &w, &h)` / `image.read(bytes, &w, &h)` (PNG: every type, interlaced; JPEG: baseline, progressive; BMP), HDR: `image.load_hdr(path, &w, &h)` (float RGB, .hdr), `image.save_hdr`, `image.why()`; `image.save_bmp(path, img, w, h)` |
| `mesh` | `mesh.simplify(dst, idx, pos, target, 0.01f, &err)` (LODs), `mesh.optimize_cache(dst, idx, n)`, `mesh.acmr`, `mesh.optimize_fetch(remap, idx)` |
| `gfx` | 3D on std/gpu: culling: `m.bounds()`, `b.moved(gfx.matrix(&tr))`, `cam.frustum(aspect)`, `gfx.visible(&f, b)`, `gfx.cull(&f, bounds, keep)`, `gfx.cull_spheres`, `gfx.sees_sphere(f, c, r)` (GPU code too); `gfx.Mesh` (pos, normal, uv, uv2, color, index: arrays), `gfx.cube()`, `gfx.sphere(n)`, `gfx.plane()`, `m.store()` (kept on the GPU), `gfx.Camera` (`.clip = {nx, ny, nz, d}`: nothing drawn under that plane: a reflection's camera; `.far = 1e30f`: none), `t.reverse_z = true` (a target's depth reversed: precise far away), `gfx.Transform` (a `vec.quat`, or `[gfx.Angles]`, or `[vec.mat4]`: any matrix), `gfx.window(win)` / `gfx.picture(w, h, px)` / `gfx.texture(t)` (a `gpu.target`), `gfx.canvas(t)` (any of them for your own `gpu.draw`), `gfx.clear(t, c)`, `gfx.text(t, x, y, "...", color, size)` (a built-in 5x7 font, ASCII; over what's there; `gfx.text_width(s, size)`, `gfx.text_height`), `gfx.blended(t)` (its draws see-through: over what's behind by alpha, depth not written), `gfx.draw_mesh(t, &m, &cam, tr)` (unlit), `gfx.draw_mesh_with(t, &m, &cam, tr, paint, extras...)` (its own pixel function: `paint(gfx.Corner c, ...)`, c's world place, normal, uv, uv2, color; `gfx.uv_at(c, r)`: where a `gfx.UV` r reads, its uv set and transform); skinned: `gfx.Skin s = {.joints, .weights, .matrices}` (the pose), `gfx.draw_skinned_with(t, &m, &s, &cam, tr, paint, ...)`; morphed: `gfx.Morph mo = {.pos, .normal, .weights}` (offsets: target after target), `gfx.draw_morphed_with(t, &m, &mo, skin_or_NULL, &cam, tr, paint, ...)`; copies in one draw: `gfx.draw_instanced_with(t, &m, &cam, tr, places, paint, ...)` (a `vec.mat4` a copy); their corners moved (wind): `gfx.draw_instanced_moved(t, &m, &cam, tr, places, Wind, sway, wind, paint, ...)`, `vec.vec3 sway(gfx.Corner c, vec.vec3 local, uint32_t copy, Wind w)` the program's |
| `gfx/model` | a glTF model (std/gltf) as std/gfx meshes: `model.Model m = model.of(&g)` (`model.of(&g, model.FULL)`: every texture, colors as sRGB, mipmapped; `model.of(&g, model.FULL, {.aniso = 16, .compress = model.COMPRESS_ALL})`: settings, zero the default; textures compressed by default: colors BC7, normal maps BC5, ...; `.cache = "folder"`: kept as .ktx2, made once; `.stream = s`: only what's near is sharp in memory, `gfx/stream`), `m.parts[i]` (`.mesh`, `.world`, `.base_color`, `.base_texture`: decoded, on the GPU, `.look`: the rest of its material, `.visible`, `.at(place)`: its Transform), `model.update(&m, &g)` after `gltf.animate` (matrices, visible, factors, a skin's pose), `model.draw(t, p, &cam, place, paint, ...)` (plain, skinned, morphed or copies, picked), `model.back_to_front(&m, place, eye, order)` (see-through parts, the farthest first), `m.store()`, `model.bounds(&m, &lo, &hi)`, `model.cameras(&g, place, out)` (the file's, as `gfx.Camera`s), `m.report`; the drawing (paint, look) the program's |
| `gfx/stream` | more textures than fit in memory: `stream.Textures *s = stream.open({.limit_mb = 512})`, `defer s.close();`, `gpu.Texture rock = s.add("rock.ktx2")` (its small levels there at once and always; the same texture gets sharper), each frame `s.see(rock, bounds, &cam, height, uv_width)` (or `s.use(rock, pixels)`) for what's drawn, then `s.next()`: sharp levels read by threads as they're needed, dropped when there's no room, all a little less sharp if it doesn't fit; `s.finish()` waits; a glTF model: `model.of(&g, model.FULL, {.cache = "cache", .stream = s})`, `model.see(&m, s, place, &cam, height)` |
| `land` | a world's ground as one file, any size: `land.save(path, {.w, .h, .cell}, heights, mixes)` or `land.make(path, shape, fill, &ctx)` (a part at a time), `land.mix({0.7f, 0.3f})` (up to 8 layers), `land.HOLE`; `land.Map *m = land.open(path)`, `m.height(x, z)`, `m.normal(x, z)`, `m.hole(x, z)`, `m.ray(from, dir, far, &hit)`; changed while it's open (drawn, solid so): `m.raise(at, radius, by)`, `flatten`, `smooth`, `paint(at, radius, layer, 0.1f)`, `cut`, `mend`, `m.brush` (your own), `m.get` / `m.put`; undo: `m.begin()`, `land.Stroke *s = m.end()`, `m.swap(s)`; `m.save_changes()` |
| `pieces` | a world larger than memory, in pieces around the camera (or each player): `[Game, Block]pieces.World *w = pieces.open(&game, load, show, drop, {.size = 64, .reach = 200, .levels = 3, .limit_mb = 1024})`: your `load` in a thread, `show` a little each frame, `drop`; each frame `w.see(cam.pos)`, `w.next()`, then `w.visible[i].data`; far ones simpler, loaded first: no holes; `.fade = 0.4f`: they come and go softly (a paint begins with `gfx.fade(c, w.visible[i].fade)`); `.cubes = true`: cut in height too (floors, caves); `w.finish()` waits, `w.at(x, z)`; `examples/terrain.c-l` |
| `gfx/terrain` | a land drawn: fine near the camera, coarser far away, no cracks or jumps, only what's around in memory: `terrain.Terrain *t = terrain.open(m)`, each frame `t.look(&cam)`, `terrain.draw_with(into, t, &cam, terrain.lit, suns, cam.pos, look, t.map, looks, layers)` (or a paint of one's own with `terrain.blend(c, map, looks, layers)`), `t.cast_all(&cs)`: its shadows; grass on it, blown by the wind: `terrain.Grass g = {.layer = 0, .wind = {0.4f, 0.1f}, .time = now}`, `terrain.draw_grass(into, t, &cam, g, light.shade, suns, cam.pos, look)`; `examples/terrain.c-l` |
| `physics/ground` | a land solid in a rigid world, near what moves only: `ground.Ground *g = ground.open(w, m)`, before each step `g.near(player, 5)`, `g.update()` |
| `gfx/light` | ready lighting for `draw_mesh_with`: `light.shade` with `light.Sun` (direction, color) and `light.Look` (color, shine, ambient, cutoff: a cut-out's holes); shadows: `light.shadow(size)`, `light.aim`, `light.cast` (`cast_skinned`, `cast_morphed`, `cast_instanced`; each caster, these and the ones below, takes a cut-out last: `..., texture, 0.5f`), `light.shadowed`; cascades (the sun's shadow near and far, following the camera): `light.Cascades cs = light.cascades(2048, 3)`, each frame `light.fit(&cs, &cam, aspect, sun, 60)`, `light.cast_all(&cs, &m, tr)` (`cast_all_skinned(&cs, &m, &skin, tr, center, radius)`, `cast_all_morphed`, `cast_all_instanced(&cs, &m, tr, places)`, `[Wind, sway]light.cast_all_moved(&cs, &m, places, wind, reach)`), `light.shadowed_cascades` (`..., cs.map, cs.to_map, cs.spheres`), `light.cascade_seen(world, map, to_map, spheres)` (any paint function: pbr's seen; a last argument, `fade`, 0.4: how much of each cascade blends into the next, 0 a hard edge); spot and point lights' shadows in an atlas: `light.Atlas a = light.atlas(4096, 512)`, each frame `a.restart()`, `light.Tiles t = light.spot_tiles(&a, pos, dir, outer, range)` (`point_tiles(&a, pos, range)`: 6), `light.cast_tiles(&a, t, &m, tr)` (`cast_tiles_skinned`, `_morphed`, `_instanced`), `pbr.shade_atlas` (each light's tiles), `light.atlas_seen(world, light_pos, a.map, a.to_map, a.rects, t)`; textures: `light.textured`, `textured_shadowed`; `gfx.Target`'s `.area`, `.depth_bias`, `.slope_bias`, `.cull`: its draws' |
| `gfx/pbr` | physically based shading (glTF's metallic-roughness) for `draw_mesh_with`: `pbr.shade` / `pbr.shadowed` with `pbr.Light`s (`pbr.SUN`, `POINT`, `SPOT`; a file's: `pbr.lights(&g, place, out)`), a `pbr.Sky` (`pbr.sky()`), `pbr.Look` (`pbr.look_of(part)`: glTF's alpha mode, OPAQUE, MASK, BLEND) and the part's five textures and where they read (`p.look.uvs`: uv sets, glTF's texture transforms); its pieces (own materials, own lighting): `pbr.surface_of(...)` (a `pbr.Surface`), `pbr.light_surface(s, lights, sky, eye, seen)`, `pbr.incoming`, `pbr.direct`, `pbr.ambient`, `pbr.ggx`, `pbr.smith`, `pbr.fresnel`, `pbr.env_brdf`; `pbr.finish(&f, t, (pbr.Finish){.tone = pbr.AGX, .bloom = b.out})` (tone maps ACES, AGX, NEUTRAL, CLAMP); bloom (`gfx/post`): `post.Bloom b = {}; post.bloom(&b, f.hdr)` (`{.quarter = true}`: under half the time); `post.exposure(&e, f.hdr, dt)` with `.auto_exposure = e.now`; `post.fxaa(ldr, screen)`; `post.upscale(small, screen, sharpness)`, FSR 1 `post.fsr(&u, small, screen, 0.8f)` (EASU then RCAS), `post.easu(small, screen)`; clustered lights: `pbr.Clusters cl = pbr.clusters(16, 9, 24)`, `pbr.cluster(&cl, &cam, aspect, w, h, lights)`, `pbr.shade_clustered` (`..., cl.cells, cl.index, cl.view`); image-based light: `pbr.Env env = pbr.environment(px, w, h, 256)` (a panorama), `pbr.shade_env` (`..., env.specular, env.diffuse, env.levels, ...`), `pbr.ambient_env`; tone mapping: `gfx.Target hdr = pbr.begin(&f, t)` (a half-float target; `pbr.Frame f = {.samples = 4}`: MSAA), draw into it, `pbr.end(&f, t, exposure)` (ACES, sRGB) |
| `json` | reading JSON: `json.Doc d = json.parse(text)` (`d.ok`, `d.why`: "line:col: ..."), `d.root.get("a").at(0).number(0)` (missing: the default), `count`, `integer`, `string`, `boolean`, `is`; `d.free()` |
| `gltf` | glTF 2.0 files to plain data (no GPU): `gltf.Model m = gltf.load("x.glb")` (`.gltf` too), `m.meshes[i].parts[k]` (`.shape`: triangles, lines, points; pos, normal, tangent, uv, color, index: std/gfx's arrays; `.attributes`: every one as floats, `gltf.uv_set(p, k)`; `.lo`, `.hi`), `m.nodes` (TRS kept: change, then `gltf.update(&m)`), `m.animations` (`gltf.animate(&m, k, t)`: posed at t seconds, step / linear / cubic), `m.skins` (`gltf.joint_matrices(&m, k, J)`, `gltf.skin_matrix(p, i, J)`: a corner's, JOINTS_0 / WEIGHTS_0 and more sets), morph targets (`p.targets`, a node's `weights`; `gltf.morph(p, w, pos, normal)`), `m.draws` (the default scene's), `gltf.draws_of(&m, k)`, `m.scenes`, `m.cameras`, `m.materials` (each texture a `TextureRef`: texture, uv set), `m.textures` (sampler settings), `m.images` (bytes), every object's `.json` (extras, other extensions), `m.report` (what it skipped); `m.free()`. Extensions read: KHR_mesh_quantization, KHR_texture_transform (`gltf.uv_at(ref, uv)`), KHR_materials_emissive_strength, KHR_materials_unlit, KHR_lights_punctual (`m.lights`, a node's `light`), EXT_mesh_gpu_instancing (a node's `instances`: matrices), KHR_materials_variants (`m.variants`, `gltf.material_for(p, v)`), the KHR_materials_* ones (a material's `ior`, `dispersion`, `specular`, `clearcoat`, `transmission`, `volume`, `sheen`, `iridescence`, `anisotropy`, `diffuse_transmission`, `spec_gloss`: each `.on` and its factors and textures), KHR_node_visibility (a node's `visible`, `shown`; a draw's `visible`), KHR_xmp_json_ld (`gltf.xmp_of(&m, x.json)`), KHR_animation_pointer (animations move any property the Object Model lets change) (`gltf.reads_extension(name)`) |
| `bc` | GPU texture compression on the CPU: `bc.encode(px, w, h, bc.BC1, out)` (BC1 color, BC4 one channel, BC5 two, BC7 color + alpha; all cores), `bc.decode(...)`, `bc.bytes(format, w, h)`, `bc.half(px, w, h, out, srgb)` (a mipmap level), `bc.mipmapped(...)` (all of them) |
| `ktx` | KTX2 texture files (a texture's levels as the GPU keeps them): `ktx.Texture t = ktx.load(path)` (`t.format`, `t.w`, `t.h`, `t.level[k]`), `t.free()`, `ktx.save(path, ktx.BC7_SRGB, w, h, levels)`, `ktx.why()`; only some levels: `ktx.Head h = ktx.head(path)`, `ktx.load_levels(path, &h, from, to)` |
| `crypto/mlkem` | ML-KEM (post-quantum key agreement), mlkem-native's verified C: `mlkem.keypair(pk, sk)`, `mlkem.encaps(ct, secret, pk)`, `mlkem.decaps(secret, ct, sk)` (sizes `mlkem.PUBLIC_768`, ...) |
| `crypto/mldsa` | ML-DSA (post-quantum signatures), mldsa-native's: `mldsa.keypair(pk, sk)`, `mldsa.sign(sig, msg, sk, context)`, `mldsa.verify(sig, msg, pk, context)` (sizes `mldsa.PUBLIC_65`, ...) |
| `crypto/x25519`, `ed25519`, `aead` | HACL*'s verified C: `x25519.keypair(pk, sk)`, `x25519.shared(secret, sk, their_pk)`; `ed25519.keypair`, `.sign(sig, msg, sk)`, `.verify(sig, msg, pk)`; `aead.seal(sealed, msg, key, nonce, extra)`, `aead.open(msg, sealed, key, nonce, extra)` (ChaCha20-Poly1305) |
| `zlib` | inflate (zlib, raw deflate): `zlib.inflate(data, &out)` (a byte list; `max`: a limit), `zlib.why()`; `zlib.crc32(data)` |
| `window` | a window, its keys and mouse: `window.open(title, w, h)`, `win.next()`, `win.key(k)`: `'A'`, `window.KEY_F1`, `KEY_KP_7`, `KEY_LEFT_SHIFT`, ..., `win.title("...")`, `win.fullscreen(true)`, `win.lock_mouse(true)` (`win.mouse_dx`, `.mouse_dy`) (X11, Win32) |

Every `std` type is freed with `x.free()`.

## Reserved

`defer` is a keyword. Names starting `cl_24926735146765970685_` are
clc's. `bool`, `true`, `false` and the `<stdint.h>` / `<stddef.h>` names are
always there (never `#include` them), and so are `alignof` / `alignas` and
`thread_local` (C23's words).
A struct, union or enum tag is a type name too: `struct point {...};` then
`point p;`.

## GPU (compute, on Vulkan)

```c
#import std/gpu

void add(size_t i, const float a[..], const float b[..], float out[..]) {
    out[i] = a[i] + b[i];
}

if (!gpu.run(n, add, {gpu.INDEX, a, b, out}))     // add for i = 0 .. n-1, on the GPU (Vulkan)
    printf("%s\n", gpu.why());
add(5, a, b, out);                                 // still a plain function on the CPU

gpu.run({w, h}, blur, {gpu.X, gpu.Y, img, out, w}) // 2D: x = 0 .. w-1, y = 0 .. h-1
gpu.run({w, h, d}, f, {gpu.X, gpu.Y, gpu.Z, grid}) // 3D (gpu.INDEX is gpu.X)
                                                   // values (not slices): up to 64 KB (past 128
                                                   // bytes in a buffer, the same in GPU code)

gpu.Batch b = {};                                  // several runs, started together
b.add(n, blur, {gpu.INDEX, img, tmp});             // (or gpu.add(&b, ...)): recorded
b.add(n, sharpen, {gpu.INDEX, tmp, out});          // tmp stays on the GPU
b.submit();                                        // starts them, returns at once
b.wait();                                          // waits, copies back (false: gpu.why())
                                                   // (b.draw(...), gpu.draw(&b, ...) too)
b.submit();                                        // again: the same adds (their slices read again)
b.reset();                                         // emptied for new adds (its GPU things kept)
b.free();

gpu.store(pos);                                    // copies pos there (not waited for); it stays
gpu.run(n, step, {gpu.INDEX, pos, vel});           // pos isn't copied in or out
gpu.load(pos);                                     // copies it back now
gpu.drop(pos);                                     // frees the GPU's copy

gpu.run(n, sum, {gpu.INDEX, gpu.LOCAL, v, sums, gpu.GROUP_MEM}, 128);  // groups of 128
gpu.run(hdr, bloom, {gpu.X, gpu.Y, src, w, h});     // into a target (or t.level(k), c.face(f)): each pixel
                                                   // bloom's value (a vec4; a float: red); with the draws
                                                   // into targets, in order; not waited for; slices const
// in sum: tile[li] = v[i]; gpu.wait_group(); ...  (tile: the group's own memory)
sum(i, 0, v, sums, one, gpu.ALONE);                // a plain CPU call: a group of one

float s, lo;
gpu.sum(a, &s);                                    // all of a's items added (false: gpu.why())
gpu.min(a, &lo);                                   // gpu.max too (empty: false; sum gives 0)
gpu.reduce(a, f, &out);                            // T f(T, T): associative and commutative

struct Corner { vec.vec3 color; gpu.Place at; };   // at: x, y from -1 to 1 (y up), z, w = 1
Corner corner(size_t i, const vec.vec2 p[..], const vec.vec3 c[..]) { ... }
vec.vec4 paint(Corner c) { ... }                   // its pixel's color (0 .. 1); c blended
uint32_t img[w * h];                               // RGBA (0xAABBGGRR), row 0 the top
gpu.draw({w, h}, img, n, corner, {gpu.INDEX, p, c}, paint, {gpu.CORNER});  // n / 3 triangles
gpu.draw(..., (gpu.Draw){.clear = 0xff000000, .depth = true, .keep = false,   // .keep: over what's
                                                                              // there, its depth too
                         .blend = gpu.BLEND_ALPHA, .shape = gpu.LINES});      // settings (0: default)
gpu.Draw how = {.cull = gpu.CULL_BACK,             // front: counterclockwise as drawn (y up); CULL_FRONT
                .depth_bias = 2, .slope_bias = 1.5f, .depth_clamp = true,   // shadow maps' casters
                .depth_test = gpu.EQUAL,           // LESS (default), LESS_EQUAL, EQUAL (after a prepass),
                                                   // GREATER, GREATER_EQUAL (reverse-Z: cleared to 0), ALWAYS
                .index = idx, .instances = 100};   // n indices (gpu.INDEX: idx[k]), 100 copies:
gpu.draw(t, 6, corner, {gpu.INDEX, gpu.INSTANCE, pos, places}, paint, {gpu.CORNER}, how);   // which copy

gpu.Texture t = gpu.texture(px, w, h);             // a picture on the GPU (id 0: gpu.why())
vec.vec4 paint(Point p, gpu.Texture t) { return gpu.sample(t, p.uv); }   // (u, v): 0 .. 1
gpu.draw(..., paint, {gpu.CORNER, t});             // t.nearest, t.repeat: set on a copy
gpu.drop_texture(t);                               // gpu.sample works on the CPU too (read back the first time)
                                                   // (textures made, changed, dropped while drawing: no waiting)
gpu.Texture m = gpu.mipmap(gpu.texture(px, w, h));  // its half sizes too: no shimmer drawn small
m.aniso = 16;                                      // anisotropic (mipmap's: 4; 0: trilinear, fastest)
gpu.ddx(c.uv); gpu.ddy(c.uv);                      // in a pixel function: the change to the next pixel
if (c.color.w < 0.5f) gpu.discard();               // in a pixel function: no pixel here (a cut-out)
gpu.Texture photo = gpu.texture(px, w, h, gpu.SRGB);   // sRGB colors: read linear (asked for)
gpu.Texture rough = gpu.texture(px, w, h, gpu.R8);     // its red alone (gpu.RG8: red, green): less memory
gpu.Texture n = gpu.mipmap(gpu.texture(px, w, h, gpu.BC5));  // compressed (BC1, BC4, BC5, BC7; _SRGB)
gpu.Texture k = gpu.texture_levels(gpu.BC7_SRGB, t.w, t.h, t.level[0..t.levels]);   // a .ktx2's (std/ktx)
gpu.add_levels(k, gpu.BC7_SRGB, 2 * w, 2 * h, sharper); gpu.drop_levels(k, 1);   // the same texture (std/gfx/stream)
gpu.Texture map = gpu.target(1024, 1024, gpu.FLOAT); // one to draw into (gpu.RGBA, SRGB, HALF: HDR): on the GPU,
gpu.draw(map, n, corner, {...}, depth, {gpu.CORNER}, how);   // read by later draws (gpu.sample); its draws
                                                   // sent together (each reads its slices at the call)
gpu.Texture hdr = gpu.target(w, h, gpu.HALF, 4);    // MSAA: 4 samples a pixel (smooth edges), averaged
gpu.Texture small = gpu.target(w, h, gpu.R11G11B10F); // HDR color in 4 bytes (also RG16F, R16F)
gpu.Texture sun = gpu.target(2048, 2048, gpu.DEPTH);  // a depth alone (a shadow map): what's drawn is its depth
float lit(Point p, gpu.Shadow map) { return gpu.shadow(map, p.uv, p.z); }   // 1 lit, 0 shadowed, blended 2 x 2
gpu.draw(atlas, ..., (gpu.Draw){.area = {0, 0, 1024, 1024}, .keep = true});  // into a part of it (x, y, w, h)
// gpu.Draw's .see_through (with .depth): hidden by what's nearer, its depth not written
gpu.Texture b = gpu.target_levels(w, h, gpu.HALF, 0); // mip levels (0: all), each drawn alone: b.level(k)
gpu.draw(b.level(k), ..., down, {gpu.CORNER, b.level(k - 1)});   // reading the level before (not its own)
gpu.sample_level(b, uv, 2.5f);                     // from level 2.5 (blended); b.level(k).w: its size
gpu.sample_grad(b, uv, dx, dy);                    // as sharp as gpu.ddx(uv), gpu.ddy(uv) say: inside an if too
vec.vec4 lit(Corner c, const gpu.Texture texs[..]) { return gpu.sample(texs[c.mat], c.uv); }   // many
                                                   // textures, any index (up to 256; texs.len, texs[i].w; texs given to a function too)
gpu.store(args);                                   // gpu.DrawArgs {count, instances, first, first_instance}
gpu.run(n, cull, {gpu.INDEX, args, ...});          // the GPU decides what draws (instances 0: not)
gpu.draw(t, 0, corner, {...}, paint, {...}, (gpu.Draw){.indirect = args, .indirect_count = counts});
                                                   // (.index with .indirect_indexed: gpu.DrawIndexedArgs)
struct G { vec.vec4 color, normal; float id; };     // several targets in one draw (MRT): a field each
gpu.draw(gpu.targets(col, nor, ids), n, corner, {...}, gbuf, {...}, how);   // G gbuf(...); the first's depth
gpu.draw(gfx.canvas(t), n, corner, {...}, paint, {...}, how);   // t any gfx.Target: window, texture, picture
gpu.Texture env = gpu.cube(256, gpu.HALF, 0);       // six faces (+x -x +y -y +z -z), levels: draw env.face(f),
vec.vec4 sky(Point p, gpu.Cube c) { return gpu.sample_dir(c, p.dir); }   // env.level(k).face(f); read along dir

window.Window *win = window.open("cube", 800, 600); // std/window (NULL: window.why())
gpu.present(win, gpu.MAILBOX);                     // its pace: VSYNC (default), VSYNC_RELAXED, MAILBOX, IMMEDIATE
defer win.close();
while (win.next()) {                               // its events; false once closed
    if (win.key(window.KEY_LEFT)) a -= 0.03f;      // held; win.pressed(' '): went down
    zoom *= 0.9f ^^ win.wheel;                     // the mouse wheel's steps since the last next()
    gpu.draw(win, 36, corner, {...}, paint, {gpu.CORNER}, how);   // into its frame
    win.show();                                    // on the screen (sent: the next frame made meanwhile)
}                                                  // win.mouse_x, .mouse_dx, .buttons, .clicked, .w, .h; win.grab(px)
// win.text: typed since the last next() (UTF-8); win.repeated(window.KEY_BACKSPACE): down or repeating;
// win.cursor(window.CURSOR_TEXT) (ARROW, HAND, RESIZE_H, RESIZE_V, MOVE, CROSS, WAIT, NONE); win.scale (1 at 96 dpi)
// win.copy("text"), win.paste(&buf) (the clipboard, UTF-8); win.dropped: files dropped since next() (str.Str)
gpu.grab(win);                                     // before win.show(): this frame copied on the GPU as shown
uint32_t ticket = gpu.read(t, x, y, w, h);         // a target's part copied back (not waited for)
gpu.read_done(ticket, px);                         // true once done (px: w x h); gfx.Picker: picking ids
size_t f = gpu.grabbed(win, px);                   // a frame or two later: the oldest ready one (0: none
                                                   // yet; never waits; gpu.grabbed(win, px, true) waits)
gpu.mark(win, "shadows");                          // a section of the frame: the draws after it timed
gpu.Time t[8];                                     // (draws into textures too; "": none open)
size_t n = gpu.times(win, t);                      // two frames later: t[i].name, t[i].ms (GPU time; never waits)
```

The function needs no mark. Its arguments go in `{ }`, checked like a call's,
with `gpu.INDEX` where the item's index goes (any place, also twice). clc checks
the function and all it calls: no pointers, heap, C library (std/math and
std/vec are fine), changing globals, recursion, strings, goto. Slices
go to the GPU (`const` ones aren't copied back; slices of structs, `bool`,
`char`, `size_t` and `mat3` items are converted), values (also structs, with
arrays) go to every item; helpers can take slices, parts `a[lo..hi]` and local
arrays; generic functions work (`[double]f` to pick one), and `gpu.run` (and
`gpu.store`, `load`, `drop`) can be called inside a generic (each version makes its GPU code).
Needs `glslc` to build (the Vulkan SDK on Windows) and Vulkan to run;
`CLC_GPU=name` picks a GPU, `gpu.device()` names it, `clc -print-glsl` shows
the GPU's code (`examples/nbody.c-l`, `examples/triangle.c-l` (the smallest draw), `examples/texture.c-l`, `examples/cube.c-l`, `examples/window.c-l` (the cube in a window, lit, its shadow) and `examples/model.c-l` (a glTF model, textured: `./model x.glb`), `examples/pbr.c-l` (the same, physically based: `./pbr x.glb`), `examples/terrain.c-l` (a land to walk on): whole programs, `make examples`). `^^`, `<<<` and `defer` work there too; `double` and `int64_t`
where the GPU has them (else `gpu.run` is false and `gpu.why()` says so).
`gpu.draw`'s pixel function can also take `gpu.X`, `gpu.Y` (its column, row);
both functions can be generic (`[float]corner`, or worked out from the `{ }` and `gpu.CORNER`),
and generic structs go to the GPU too (`[Skin, 2]Vert v[..]`, a `[float]Lit` corner; their
left-out fields aren't there, `type.kind` keeps only the branch a version takes);
both functions' slices are `const`, the picture starts cleared.

## License

MIT: [LICENSE](LICENSE). Some modules of `std/` hold other people's work,
under licenses of the same kind: [THIRD_PARTY.md](THIRD_PARTY.md) lists them,
and what to put with a program you ship.
