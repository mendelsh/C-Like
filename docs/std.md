# c-like standard library (std/)

`#import std/NAME`. Every std type is freed with `x.free()`; write the
`defer x.free();` right after making it. The full comment at the top of
each `std/NAME.c-l` is the detailed reference; this page is the summary.
All examples build and run (`docs/check.sh`).

| module | what |
|---|---|
| [`list`](#list) | growing array that is also a slice |
| [`stable_list`](#stable_list) | growing list whose items never move |
| [`map`](#map) | fast hash map, any key type |
| [`stable_map`](#stable_map) | the same, but pairs never move: pointers to values stay good |
| [`str`](#str) | string views (`Str`) and builders (`Buf`) |
| [`file`](#file) | read / write files, lines |
| [`watch`](#watch) | a folder's changes as they happen (files added, written, removed) |
| [`mem`](#mem) | typed malloc / copy / load / store |
| [`sort`](#sort-and-hash), [`hash`](#sort-and-hash) | sort, search, hash and `==` for any type |
| [`math`](#math-bits-time-random) , `bits`, `time`, `random` | numbers, bit tricks, a clock, random numbers |
| [`arena`, `heap`, `fixed`](#allocators) | allocators for the containers |
| [`bitset`, `ids`, `slab`, `lifo`, `frame`](#bitset-ids-slab-lifo-frame) | a set of small numbers as bits; ids handed out and back; memory for many things of one size; scratch memory for a step (a stack, a bumped frame) |
| [`json`](#json) | parse JSON into a tree |
| [`type`, `field`](language.md#types-and-fields-at-compile-time) | compile-time type questions |
| [`thread`](#thread) | threads, mutex, condition, once, thread-local |
| [`net`](#net) | TCP, UDP, addresses, Poll (IPv4 and IPv6) |
| `atomic` | `atomic.add(&n, 1)`, `compare_swap`, `load`, `store` (threads, GPU) |
| `sha256`, `zlib`, `image` | SHA-256; inflate + crc32; PNG / JPEG / BMP load, BMP save |
| [`crypto/mlkem`, `crypto/mldsa`](#crypto) | post-quantum key agreement (ML-KEM) and signatures (ML-DSA), from verified C |
| [`crypto/x25519`, `crypto/ed25519`, `crypto/aead`](#crypto) | key agreement, signatures, encryption (ChaCha20-Poly1305), from HACL*'s verified C |
| `bc` | GPU texture compression on the CPU: `bc.encode(px, w, h, bc.BC7, out)` (BC1, BC4, BC5, BC7; threads), `bc.decode`, `bc.bytes`, `bc.half` (a mipmap level), `bc.mipmapped` (all levels) |
| `ktx` | KTX2 texture files: `ktx.load(path)` (`t.level[k]`: level k's bytes), `ktx.save(path, ktx.BC7_SRGB, w, h, levels)`, some levels only: `ktx.head(path)`, `ktx.load_levels(path, &head, from, to)` |
| [`vec`](#vec) | vectors, matrices, quaternions (`vec3`, `mat4`, `@`) |
| [`simd`](#simd), `simd8` | four floats at once (SSE2, NEON, plain C: the same numbers), 3D vectors in registers and four at a time; eight at once (AVX2) |
| [`ode`](#ode) | stepping a system through time: motion (Euler, Verlet, Yoshida 4) and any `y' = f(t, y)` (RK4, RK45 with error control) |
| [`physics/collision`](#physicscollision) | shapes and how they meet (Box3D's, for any solver): sphere, capsule, convex hull, mesh, height field, compound; mass, bounds, ray and shape casts, GJK distance, time of impact, contact points |
| [`physics/articulated`](#physicsarticulated) | bodies joined in a tree, in reduced coordinates (no drift): pendulums, chains, robots, a top, a free body; springs, motors, hard limits; balls and points against walls, with friction, each met at its time; closed loops; Featherstone's ABA, RNEA, CRBA; double (or float), stepped by std/ode |
| [`physics/exact`](#physicsexact) | balls, boxes and walls where each contact matters (billiards, Newton's cradle, bounces, rolling, a box sliding, landing, stacked): double, hard contacts, each impact at its time, Newton's law, the exact friction cone, solved to a tolerance |
| [`physics/fluid`](#physicsfluid) | liquids by SPH (weakly compressible): particles, a tank's walls, pressure and viscosity between neighbours (momentum kept), steps cut for the speed of sound; on the GPU too |
| [`physics/particles`](#physicsparticles) | forces on point masses for your force function: N-body gravity (exact, threads), uniform gravity, drag, springs; energy and momentum |
| [`physics/rigid`](#physicsrigid) | rigid bodies in 3D on Box3D: a `World` you step, bodies and shapes that stack, rest, roll, slide and bounce, joints, queries, events; Box3D's API in c-like names |
| [`physics/scene`](#physicsscene) | the solvers in one scene: a rigid world and articulated trees touching (a link's shape is a body in the rigid world that follows it; what rigid bodies push it with goes back to the tree's joints) |
| [`physics/soft`](#physicssoft) | soft bodies by XPBD: points, rods (stiff or springy), tetrahedra keeping their volume, walls and balls with friction; ropes, cloth, jelly |
| [`physics/space`](#physicsspace) | which points are near which: a grid (spatial hash) built in O(n), `near` and `pairs` within a radius; boxes, rays, and `physics/space/bvh`: a dynamic tree of boxes (query, ray and box casts) |
| [`gpu`, `window`, `gfx`, `gltf`](#gpu-window-graphics) | Vulkan compute and drawing, windows, 3D, glTF |
| [`audio`](#audio) | sound: play files (WAV, FLAC, MP3), mix, loop, fade, pitch, 3D; your own samples (`fill`); files read into floats; from miniaudio |

## list

`[T]list.List` is a `T[..]` slice (`l.ptr`, `l.len`, `l[i]`) with its
capacity stored before `ptr[0]`. Empty: `{}`. Passes to any `T[..]`
parameter.

| call | |
|---|---|
| `l.push(x)` | add at the end (`l = list.push(l, x)`) |
| `l.pop(&x)` / `l.pop()` | remove the last (nothing if empty) |
| `l[i]`, `l.get(i)`, `l.set(i, x)`, `l.last()` | read / write; `last` is a `T *` (NULL if empty) |
| `l.insert(i, x)`, `l.remove(i, &x)`, `l.swap_remove(i)` | in the middle (`remove` keeps order) |
| `l.append(slice)` | add many |
| `l.reserve(n)`, `l.resize(n)`, `l.clear()`, `l.shrink()`, `l.cap()` | capacity |
| `l.free()` | free (empty again); never `free(l.ptr)` |
| `[int, SHRINK = 4]list.List` | shrinks itself at 1/4 used |
| `[int, ALLOC = arena.Arena]list.List l = list.with(&a)` | another allocator |

```c
#include <stdio.h>
#import std/list

int sum(const int v[..]) {
    int s = 0;
    for (size_t i = 0; i < v.len; i++) s += v[i];
    return s;
}

int main(void) {
    [int]list.List l = {};
    defer l.free();
    for (int i = 1; i <= 5; i++) l.push(i * 10);
    l.remove(0);
    l.insert(0, 1);
    l.append({7, 8});
    int last = 0;
    l.pop(&last);
    printf("%zu %d %d %d %d\n", l.len, l[0], *l.last(), last, sum(l));
    return 0;
}
```
```output
6 1 7 8 148
```

A slice of a list (or a copy of the list) is invalid after it grows.
Lists of structs work as you'd expect: `[point]list.List ps = {}; ps.push({1, 2});`.

## stable_list

`[T]stable_list.List`: `push`, `pop`, `at(i)` (a `T *` that stays valid
while the list grows), `get`, `set`, `last`, `add` (one more item, not set
yet: its pointer), `drop(n)`, `clear`, `cap`, `free`. Not a slice: no
`l[i]`. Use it when you keep pointers to items.

`at(i)` costs more than a list's `l[i]`. To walk all items as fast as an
array, go block by block: `for (size_t b = 0; b < l.used_blocks(); b++)`
with `T part[..] = l.block(b);`. To save an item's place, a handle reads
faster than an index: `size_t h = l.handle(i);`, `l.at_handle(h)`,
`l.index(h)`. Settings: `ALLOC`, and `HANDLE_BITS = 40` (handles that fit
in 5 bytes).

```c
#include <stdio.h>
#import std/stable_list

struct node { int id; node *parent; };

int main(void) {
    [node]stable_list.List nodes = {};
    defer nodes.free();
    nodes.push({0, NULL});
    node *root = nodes.at(0);
    for (int i = 1; i < 100; i++) nodes.push({i, root});   // root stays valid
    printf("%zu %d\n", nodes.len, nodes.at(99).parent.id);
    return 0;
}
```
```output
100 0
```

## map

`[K, V]map.Map *m = map.create_map();` (NULL with no memory; a NULL map
acts empty). Keys are hashed and compared by `std/hash`: numbers, structs
field by field, `char *` and `str.Str` by their text. Keys and values are
passed by pointer and copied in. **No iteration**: keep the keys in a list
if you need to walk them. The pairs **move when the map grows**: a pointer
from `at` is good until the next `add` or `insert`. To keep such pointers,
use [`stable_map`](#stable_map).

| call | |
|---|---|
| `m.add(&k, &v)` | false if `k` is there (or no memory) |
| `m.insert(&k, &v)` | add or replace |
| `m.get(&k, &v)` | true if found (`v` gets a copy); `m.get(&k)` just tests |
| `m.at(&k)` | `V *` into the map, or NULL (good until the next `add` or `insert`; `get_ptr` is the same) |
| `m.at_many(keys, found)` | `found[i] = m.at(&keys[i])` for slices `K keys[..]`, `V *found[..]`: in a big map much faster than one by one |
| `m.remove(&k)` | |
| `m.count`, `m.capacity`, `m.bytes()` | keys; keys before the table grows; its memory |
| `m.free()` | |
| `[K, V, same, hash_fn]map.Map` | your own `bool same(const K *, const K *)`, `uint64_t hash_fn(const K *)` |
| `map.create_map(1000)` | room for 1000 keys from the start: no growing on the way |
| `map.create_map(64, &arena)` with `ALLOC = arena.Arena` | another allocator |

```c
#include <stdio.h>
#import std/map
#import std/str

int main(void) {
    [str.Str, int]map.Map *ages = map.create_map();
    defer ages.free();
    str.Str names[] = {"ada", "bob", "ada"};
    for (size_t i = 0; i < names.len; i++) {
        int *n = ages.at(&names[i]);
        if (n) *n += 1;
        else { int one = 1; ages.add(&names[i], &one); }
    }
    str.Str key = "ada";
    int got = 0;
    bool found = ages.get(&key, &got);
    printf("%d %d %zu\n", found, got, ages.count);
    return 0;
}
```
```output
1 2 2
```

A `str.Str` key points at its text: the text must outlive the map entry.

## stable_map

`[K, V]stable_map.Map *m = stable_map.create_map();`: every function of
[`map`](#map), and a pair never moves: a pointer to a value stays good
while the map grows, until its key is removed.

Which one: `map` finds and removes faster. `stable_map` is for keeping
pointers to values, and for filling a map with big values (from about 64
bytes): growing copies none of them, so that is about 2 to 3 times faster,
in half the memory.

```c
#include <stdio.h>
#import std/stable_map

int main(void) {
    [int, double]stable_map.Map *m = stable_map.create_map();
    defer m.free();
    int first = 1;
    m.add(&first, &(double){0.5});
    double *kept = m.at(&first);
    for (int i = 2; i < 10000; i++) m.add(&i, &(double){0});
    *kept += 1;                              // still the value of key 1
    printf("%g\n", *m.at(&first));
    return 0;
}
```
```output
1.5
```

## str

`str.Str` is `const char[..]` (a view, no `'\0'`); `str.Buf` is
`[char]list.List` (a string you build). Any `const char[..]` (a literal, a
`char[..]`, a Buf) goes where a `Str` is wanted. Only `Buf` functions
allocate.

| group | calls |
|---|---|
| compare | `eq(a, b)`, `cmp`, `starts_with`, `ends_with`, `contains` |
| search | `find(s, part)`, `find_char(s, c)` (both `str.NONE` if absent), `count(s, part)` |
| cut | `trim`, `trim_start`, `trim_end`, `cut(s, sep, &before, &after)`, `next(&rest, sep, &part)` (split loop) |
| numbers | `to_int(s, &i64)`, `to_uint(s, &u64)`, `to_float(s, &d)` (false if not a number) |
| change | `lower(s)`, `upper(s)` (ASCII, in place on a `char[..]`) |
| build | `b.add(s)`, `b.add_char(c)`, `b.add_int(n)`, `b.add_uint(n)`, `b.add_float(d)`, `b.push(c)`, `b.free()` |
| into your buffer | `put_int(buf, n)`, `put_uint`, `put_float`: return the filled part |
| C | `str.from_c(p)` (C string → Str), `b.c()` (Buf → C string, adds a `'\0'` past len) |
| output | `str.print(s)`, `str.println(s)`, `str.write(FILE *, s)` |

```c
#include <stdio.h>
#import std/str

int main(void) {
    str.Str rest = "red, green ,blue";
    str.Str part;
    str.Buf out = {};
    defer out.free();
    while (str.next(&rest, ",", &part)) {
        out.add(part.trim());
        out.add_char('|');
    }
    out.add_int(-42);
    str.println(out);
    printf("%s %zu %d\n", out.c(), str.find(out, "green"), str.eq("ab", "ab"));
    return 0;
}
```
```output
red|green|blue|-42
red|green|blue|-42 4 1
```

Print a `Str` with C: `printf("%.*s", (int)s.len, s.ptr)`.

## file

| call | |
|---|---|
| `char data[..] = file.read_all(path)` | whole file (`data.ptr` NULL on error); free with `mem.free(data.ptr)` |
| `file.write_all(path, data)` | false on error |
| `file.File f = file.open(path, "r")` | C's `FILE *` with receivers (NULL on error); always binary |
| `f.seek(at)`, `f.size()` | the next read from byte `at`; the file's bytes (-1: a pipe) |
| `f.read(buf)` | fills a slice, returns the filled part (`.len` 0 at the end) |
| `f.write(s)`, `f.close()` | |
| `f.line(&buf)` | next line into a `str.Buf`, no `'\n'` / `'\r'`; false at the end |
| `f.line_into(buf, &part)` | next line into your memory |

## watch

`std/watch`: a folder and every folder in it watched; its changes asked for
when the program likes (once a frame), never waited for.

| call | |
|---|---|
| `watch.Watch *w = watch.open(path)` | NULL if it can't (`watch.why()`); `defer w.close();` |
| `watch.open(path, true)` | the files' sizes and times compared every quarter second instead of the system's notices (a network drive; not on Windows, where it's ignored) |
| `w.next(&c)` | the next change into a `watch.Change` (false: none now): `c.kind` `watch.ADDED` (made or moved in), `CHANGED` (written: once a save, or a few), `REMOVED` (deleted or moved out; a rename is both), `LOST` (too many at once: look again); `c.path` under the folder (`"game/player.c-l"`, `/` between names; until the next `w.next`); `c.folder` |

Linux: inotify (each folder watched, new ones too). 64-bit Windows:
ReadDirectoryChangesW. macOS and other systems: the polling one. A new file
may come as ADDED alone or ADDED then CHANGED, by system.

```c
#include <stdio.h>
#import std/watch

int main(void) {
    watch.Watch *w = watch.open(".");
    if (!w) return 1;
    defer w.close();
    watch.Change c;
    while (w.next(&c)) printf("%.*s\n", (int)c.path.len, c.path.ptr);   // (nothing yet)
    printf("watching\n");
    return 0;
}
```
```output
watching
```

```c
#include <stdio.h>
#import std/file
#import std/str
#import std/mem

int main(void) {
    if (!file.write_all("notes.txt", "one\ntwo\nthree\n")) return 1;
    char data[..] = file.read_all("notes.txt");
    if (!data.ptr) return 1;
    defer mem.free(data.ptr);

    file.File f = file.open("notes.txt", "r");
    if (!f) return 1;
    defer f.close();
    str.Buf line = {};
    defer line.free();
    int n = 0;
    size_t longest = 0;
    while (f.line(&line)) {
        n++;
        if (line.len > longest) longest = line.len;
    }
    printf("%zu bytes, %d lines, longest %zu\n", data.len, n, longest);
    remove("notes.txt");
    return 0;
}
```
```output
14 bytes, 3 lines, longest 5
```

## mem

Typed memory: counts, not bytes; the type comes from where the result goes
(or `[int]mem.alloc(10)`); a count too big gives NULL.

| call | |
|---|---|
| `T *p = mem.alloc(n)`, `mem.zero(n)` | n items (zeroed) |
| `p = mem.grow(p, n)` | realloc (NULL: p unchanged) |
| `mem.copy(to, from, n)`, `mem.move(...)`, `mem.set_zero(p, n)`, `mem.same(a, b, n)`, `mem.swap(&a, &b)` | |
| `mem.free(p)` | |
| `T *p = mem.alloc_aligned(n, align)`, `mem.zero_aligned(n, align)`, `mem.free_aligned(p)` | at a multiple of align bytes (32: AVX, 64: a cache line) |
| `mem.wipe(p, n)` | zero that the compiler can't drop (secrets) |
| `T v = mem.load(addr)`, `mem.store(addr, v)` | any address, unaligned too |
| `alloc_bytes`, `zero_bytes`, `grow_bytes`, `copy_bytes`, `move_bytes`, `set_bytes`, `same_bytes` | untyped |

```c
#include <stdio.h>
#import std/mem

struct point { int x, y; };

int main(void) {
    point *ps = mem.zero(4);
    if (!ps) return 1;
    defer mem.free(ps);
    ps[3] = (point){7, 8};
    ps = mem.grow(ps, 8);
    uint8_t bytes[8] = {0, 0x78, 0x56, 0x34, 0x12};
    uint32_t w = mem.load(bytes + 1);            // little-endian machines
    printf("%d %x\n", ps[3].y, w);
    return 0;
}
```
```output
8 12345678
```

## sort and hash

`sort.sort(s)` sorts any slice (or array, or list) in place by the default
order: numbers by value, strings by bytes, structs field by field. Another
order: `[T, less]sort.sort(s)` with `bool less(const T *a, const T *b)`.
Also `is_sorted`, `lower(s, &key)`, `find(s, &key)` (`sort.NONE` if
absent), `cmp`, `less`.

`hash.of(&x)` and `hash.eq(&a, &b)` work on any type (field by field;
`char *` and `str.Str` by text; a union is a compile error). Raw: `hash.bytes(p, n, seed)`,
`hash.str(cstr, seed)`, `hash.u64(v, seed)`. Not attack-resistant.

```c
#include <stdio.h>
#import std/sort
#import std/hash

struct person { const char *name; int age; };

bool by_age(const person *a, const person *b) { return a.age < b.age; }

int main(void) {
    int a[] = {5, 2, 9, 1};
    sort.sort(a);
    int key = 5;
    person ps[] = {{"cy", 40}, {"ab", 30}, {"bo", 20}};
    sort.sort(ps);                         // by name, then age
    printf("%d%d%d%d %zu %s\n", a[0], a[1], a[2], a[3], sort.find(a, &key), ps[0].name);
    [person, by_age]sort.sort(ps);
    person q = {"bo", 20};
    printf("%s %d\n", ps[0].name, hash.eq(&ps[0], &q) && hash.of(&ps[0]) == hash.of(&q));
    return 0;
}
```
```output
1259 2 ab
bo 1
```

## math, bits, time, random

| module | calls |
|---|---|
| `math` | `abs`, `min`, `max`, `floor`, `ceil`, `round`, `trunc`, `sqrt` (any number type, in its own precision); `sin cos tan asin acos atan atan2 sinh cosh tanh exp exp2 log log2`; `math.PI_F`, `math.PI_D` (no plain PI) |
| `bits` | `lsb`, `msb`, `trailing`, `leading`, `count`, `is_pow2`, `next_pow2`, `swap` (byte order) |
| `time` | `uint64_t t = time.now_ns()`, `time.since(t)` (seconds, double): a monotonic clock, not the date |
| `random` | `random.Rand r = random.seeded(42)` (or `fresh()`, `secure()`, `paranoid()`); `r.u64()`, `r.u32()`, `r.f64()`, `r.f32()`, `r.range(lo, hi)` (inclusive), `r.below(n)`, `r.shuffle(slice)`, `r.bytes(buf)`. One Rand per thread |

```c
#include <stdio.h>
#import std/math
#import std/bits
#import std/time
#import std/random

int main(void) {
    uint64_t t0 = time.now_ns();
    random.Rand r = random.seeded(1);
    int die = (int)r.range(1, 6);
    int cards[] = {1, 2, 3, 4};
    r.shuffle(cards);
    printf("%d %d %d %d\n", math.abs(-3), math.sqrt(2.0f) * math.PI_F > 4,
           bits.count(0xF0u), bits.next_pow2(100u));
    printf("%d %d\n", die >= 1 && die <= 6, time.since(t0) >= 0);
    return 0;
}
```
```output
3 1 4 128
1 1
```

## thread

| call | what |
|---|---|
| `thread.Thread t = thread.start(f, &arg)` | `f(&arg)` in a new thread; `f` takes a pointer of any type and returns nothing; `t.ok` false if it couldn't (`thread.why()`) |
| `t.join()` | wait until it's done (once per thread; false if not started or joined already) |
| `thread.Mutex m = {};` | `m.lock()`, `m.unlock()`, `m.try_lock()`; `{}` is ready, no free |
| `thread.Cond c = {};` | `c.wait(&m)` (in a `while` loop), `c.wait_for(&m, seconds)` (false: timed out), `c.signal()`, `c.broadcast()` |
| `static thread.Once o;` | `o.run(f)`: `f()` exactly once; the others wait until it's done |
| `static thread_local int x;` | each thread has its own `x` (C23's word, built in) |
| `thread.cpus()`, `thread.sleep(s)`, `thread.yield()`, `thread.id()` | CPU count, sleep in seconds, let others run, this thread's number |
| `thread.Semaphore s = {};` | `s.acquire()` (waits while the count is 0, takes 1), `s.release()` (gives 1); `s.count` the start |
| `thread.Pool *p = thread.pool(workers, capacity)` | `workers - 1` threads (this thread the other), for `capacity` tasks between `p.reset()`s; `p.free()` |
| `thread.Task *t = p.add(f, ctx)`, `p.finish(t)` | `f(ctx)` on a worker; `finish` waits, running pending tasks meanwhile (full: `f` runs at once, NULL) |
| `p.parallel_for(n, min, fn, ctx)` | `fn(start, end, worker, ctx)` over blocks of `[0, n)` on all the workers, back when done; `worker` indexes per-worker state |
| `thread.Blocks b = thread.blocks(n, min, workers, fn, ctx)` | the same cut for your own tasks: `b.tasks()` of them, each `b.work(i)` |

Results go back through what the argument points to. Don't copy a
`Mutex`, `Cond`, `Once` or `Semaphore` that is in use. Linux / macOS:
pthreads; 64-bit Windows: its own threads (no `windows.h`).

The pool is Box3D's scheduler (std/physics/rigid steps on it): one
thread, its owner, adds tasks and waits; blocks of at least `min` items,
up to 32 a worker, then larger, claimed one at a time (a worker done
early takes the next).

```c
#include <stdio.h>
#import std/thread

struct Sum { int64_t by_worker[8]; };

void add_range(int start, int end, int worker, void *ctx) {
    Sum *s = ctx;
    for (int i = start; i < end; i++) s.by_worker[worker] += i;
}

int main(void) {
    thread.Pool *p = thread.pool(4, 64);
    defer p.free();
    Sum s = {};
    p.parallel_for(1000, 10, add_range, &s);
    int64_t total = 0;
    for (int w = 0; w < 8; w++) total += s.by_worker[w];
    printf("%lld\n", (long long)total);
    return 0;
}
```
```output
499500
```

```c
#include <stdio.h>
#import std/thread

struct Part { int64_t from, to, sum; };

void add_up(Part *p) {
    for (int64_t i = p.from; i < p.to; i++) p.sum += i;
}

struct Counter { thread.Mutex m; int n; };

void count(Counter *c) {
    for (int i = 0; i < 1000; i++) {
        c.m.lock();
        c.n++;
        c.m.unlock();
    }
}

int main(void) {
    Part parts[4];
    thread.Thread ts[4];
    for (int i = 0; i < 4; i++) {
        parts[i] = (Part){i * 250, (i + 1) * 250, 0};
        ts[i] = thread.start(add_up, &parts[i]);
    }
    int64_t total = 0;
    for (int i = 0; i < 4; i++) {
        ts[i].join();
        total += parts[i].sum;
    }
    Counter c = {};
    for (int i = 0; i < 4; i++) ts[i] = thread.start(count, &c);
    for (int i = 0; i < 4; i++) ts[i].join();
    printf("%lld %d\n", (long long)total, c.n);
    return 0;
}
```
```output
499500 4000
```

## net

One type, `net.Socket`, for a TCP connection, a TCP listener and a UDP
socket. `s.ok` false: `net.why()`. After `recv` / `send` / `accept`,
`s.status` is `net.OK`, `net.CLOSED` (the other side is done), `net.AGAIN`
(non-blocking or timed out: nothing yet) or `net.FAILED`.

| call | what |
|---|---|
| `net.tcp_connect(host, port)` | a connected TCP socket (a name or numbers: `"example.com"`, `"10.0.0.1"`, `"::1"`) |
| `net.tcp_listen(host, port)` | a listener (`""`: every address, IPv6 and IPv4; port 0: a free one, `l.local().port()`) |
| `l.accept()` | the next connection (waits, unless not blocking) |
| `s.send(data)` | sends all of it (a string, `str.Buf`, `char[..]`): how many bytes went |
| `char got[..] = s.recv(buf)` | the part of `buf` filled; empty: look at `s.status` |
| `net.udp_open(host, port)` | a UDP socket (`""`, 0: any address, any port) |
| `u.send_to(addr, data)`, `u.recv_from(buf, &from)` | one message each |
| `s.close()`, `s.close_send()` | close; or just this side's sending (TCP) |
| `s.set_blocking(false)`, `s.timeout(seconds)`, `s.no_delay(true)`, `u.broadcast(true)`, `u.join_group(addr)` | options |
| `net.addr("1.2.3.4", 80)`, `net.resolve(host, port, out)` | an address from numbers; a name's addresses |
| `a.text(buf)`, `a.port()`, `a.is_ip6()`, `net.same(&a, &b)`, `s.local()`, `s.peer()` | addresses |
| `net.Poll p = {};` `p.add(s, net.READ \| net.WRITE)`, `p.wait(seconds)`, `p.items[i].got`, `p.remove(i)`, `p.free()` | many sockets on one thread |

Windows (64-bit): ws2_32.dll, loaded at first use; no link flag. Not
here: TLS, HTTP.

```c
#include <stdio.h>
#import std/net

int main(void) {
    net.Socket l = net.tcp_listen("127.0.0.1", 0);   // a free port
    defer l.close();
    net.Addr at = l.local();
    net.Socket a = net.tcp_connect("127.0.0.1", at.port());
    defer a.close();
    net.Socket b = l.accept();
    defer b.close();

    a.send("ping");
    char buf[64];
    char got[..] = b.recv(buf);
    printf("%.*s\n", (int)got.len, got.ptr);

    a.close_send();                                   // no more from a
    got = b.recv(buf);
    printf("%zu %d\n", got.len, b.status == net.CLOSED);

    net.Addr x = net.addr("::1", 8080);
    char text[64];
    char t[..] = x.text(text);
    printf("%.*s\n", (int)t.len, t.ptr);
    return 0;
}
```
```output
ping
0 1
[::1]:8080
```

## Allocators

Containers take `ALLOC = ...` (default `heap.Heap`, which costs no
room). An allocator is a struct with `alloc`, `grow`, `free`.

| allocator | |
|---|---|
| `arena.Arena a = {};` | big blocks, `a.free_all()` frees everything at once; `a.alloc(n)` for raw memory |
| `fixed.Fixed f = fixed.over(buf);` | inside your own buffer, never malloc; `f.reset()` |
| `heap.Heap` | malloc (the default) |

```c
#include <stdio.h>
#import std/list
#import std/arena

int main(void) {
    arena.Arena a = {};
    defer a.free_all();
    [int, ALLOC = arena.Arena]list.List l = list.with(&a);
    for (int i = 0; i < 1000; i++) l.push(i);
    char *scratch = a.alloc(256);
    printf("%zu %d %d\n", l.len, l[999], scratch != NULL);
    return 0;
}
```
```output
1000 999 1
```

## bitset, ids, slab, lifo, frame

Box3D's helpers, for any program. Each takes `ALLOC` like the containers
(a name alone is std/heap's: `bitset.Set` is `[heap.Heap]bitset.Set`; an
allocator with state is passed to `make` / `with`).

| | |
|---|---|
| `bitset.Set s = bitset.make(n);` | room for n bits; `s.resize(n)` (all clear), `s.set(i)`, `s.set_grow(i)`, `s.clear(i)`, `s.get(i)`, `s.merge(&t)` (`s \|= t`), `s.count()`, `s.bytes()` |
| `ids.Pool p = {};` | `p.take()` (the last given back, else the next new), `p.put(id)`, `p.count()` (in use), `p.capacity()` (ever handed out), `p.is_free(id)` |
| `slab.Slab s = slab.make(size, n);` | things of `size` bytes (16-aligned, where they stay): `s.take()`, `s.put(p)`, `s.count()`; blocks of 256 |
| `lifo.Stack s = lifo.make(bytes);` | `s.push(n, name)` (32-aligned), `s.pop(p)` (the last pushed first); past the block: the allocator's; `s.grow()` between uses fits the most pushed |
| `frame.Frame f = frame.make(bytes);` | passed by value: `f.bump(n)` (16-aligned) is free again when the copy is gone; `f.sync()` between steps frees what overflowed and grows the block |

```c
#include <stdio.h>
#import std/bitset
#import std/ids
#import std/frame

int sum_squares(frame.Frame f, int n) {
    int *sq = f.bump(n * sizeof(int));       // gone when this returns
    int s = 0;
    for (int i = 0; i < n; i++) s += sq[i] = i * i;
    return s;
}

int main(void) {
    bitset.Set seen = bitset.make(100);
    defer seen.free();
    seen.resize(100);
    for (int i = 0; i < 100; i += 7) seen.set(i);
    ids.Pool p = {};
    defer p.free();
    int a = p.take(), b = p.take();
    p.put(a);
    frame.Frame f = frame.make(1024);
    defer f.free();
    printf("%d multiples of 7; ids %d %d, then %d; %d\n", seen.count(), a, b, p.take(), sum_squares(f, 10));
    return 0;
}
```
```output
15 multiples of 7; ids 0 1, then 0; 285
```

## json

`json.Doc d = json.parse(text)` (`d.ok`, `d.why` like `"3:14: expected , or ]"`;
free with `d.free()`). Lookups take NULL and return their default, so chains
need no checks: `d.root.get("a").at(0).number(0)`. Also `count`, `integer`,
`string` (a `str.Str`), `boolean`, `is(v, json.ARRAY)`. A `Value` has
`.kind` (`NIL`, `BOOL`, `NUMBER`, `STRING`, `ARRAY`, `OBJECT`); objects keep
their members in `.items` (each with `.key`).

```c
#include <stdio.h>
#import std/json
#import std/str

int main(void) {
    json.Doc d = json.parse("{\"name\": \"cube\", \"size\": [2, 3.5], \"on\": true}");
    defer d.free();
    if (!d.ok) { printf("%s\n", d.why); return 1; }
    str.Str name = d.root.get("name").string("?");
    printf("%.*s %g %zu %d %lld\n", (int)name.len, name.ptr,
           d.root.get("size").at(1).number(0), d.root.get("size").count(),
           d.root.get("on").boolean(false), d.root.get("missing").integer(-1));
    return 0;
}
```
```output
cube 3.5 2 1 -1
```

## land

A world's ground in one file: a grid of heights, a mix of up to 8 layers at
each point, holes; cut into patches at every level of detail, so only what's
needed is read, however large it is. `gfx/terrain` draws it,
`physics/ground` makes it solid.

| | |
|---|---|
| `land.save(path, {.w, .h, .cell}, heights, mixes)` | from arrays of `(w + 1) * (h + 1)` points, row by row (z), `cell` apart; no mixes: all the first layer; `.lo`, `.hi`: the heights' range (kept in 16 bits; none: their own) |
| `land.make(path, {.w, .h, .cell, .lo, .hi}, fill, &ctx)` | from a function, a part at a time (any size, little memory): `fill(ctx, x, z, w, h, land.Point out[..])` puts `{height, mix}` of the points from (x, z) on |
| `land.mix({0.7f, 0.3f})`, `land.share(mix, k)` | layers' shares as one number; `land.HOLE`: the cell from this point on isn't there |
| `land.Map *m = land.open(path)` | `defer m.close();` (NULL: `land.why()`); `m.w`, `m.h`, `m.cell`, `m.lo`, `m.hi`; `m.at`: where its corner is in the world (yours to set) |
| `m.height(x, z)`, `m.normal(x, z)`, `m.hole(x, z)`, `m.mix_at(x, z)` | the ground there, exactly the triangle's (some 50 ns; a patch the first time: 0.04 ms); one thread |
| `m.ray(from, dir, far, &hit)` | where a ray first meets the ground (the mouse on it; no physics; some 0.02 ms) |
| `m.raise(at, radius, by)`, `m.flatten(at, radius, height, strength)`, `m.smooth(at, radius, strength)` | brushes: the ground around `at` changed, most in the middle; small steps each frame add up |
| `m.paint(at, radius, layer, strength)`, `m.cut(at, radius)`, `m.mend(at, radius, layer)` | more of a layer; a hole; no holes |
| `m.brush(at, radius, f, &ctx)` | one of your own: `f(ctx, &p, x, z, near)` changes `p.height`, `p.mix`; `near`: 1 in the middle, 0 at the rim |
| `m.get(x, z, w, h, out)`, `m.put(x, z, w, h, in)` | the grid's points themselves (`land.Point`) |
| `m.begin()`, `land.Stroke *s = m.end()`, `m.swap(s)` | what changed between them, undone; swapped again: done again; `s.free()` |
| `m.save_changes()` | what changed, into the file (until then only in memory; `m.unsaved` patches of it) |
| `m.patch(level, i, j)`, `m.read(f, level, i, j, &p)`, `m.range(...)` | a patch itself (65 x 65 points), with a thread's own file (`m.reader()`); its lowest and highest |

8 bytes a point and a third more: 8 x 8 km at 1 m, 740 MB.

Changes show at once: `gfx/terrain` draws them from its next `look`,
`physics/ground` has them solid 3 updates later; the height, normals, holes
and every coarser level follow. Heights stay between `m.lo` and `m.hi`: a land
to be sculpted is made with room (`.lo`, `.hi`). A brush of 16 m takes some 0.2
ms, one of 128 m 3 ms; what's changed and not saved, 51 KB a patch. All of it by
the one thread that asks the land's heights.

```c
#include <stdio.h>
#import std/land

void fill(float *steep, int x, int z, int w, int h, land.Point out[..]) {
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {
            bool well = x + i == 40 && z + j == 40;
            out[j * w + i] = (land.Point){*steep * (float)(x + i), well ? land.HOLE : land.mix({1, 1})};
        }
    }
}

int main(void) {
    float steep = 0.5f;
    if (!land.make("a.land", {.w = 300, .h = 200, .cell = 2, .lo = 0, .hi = 150}, fill, &steep)) return 1;
    defer remove("a.land");
    land.Map *m = land.open("a.land");
    if (!m) return 1;
    defer m.close();
    printf("%d levels, %.1f high at 100, rock %.2f, hole %d %d\n", m.levels, m.height(100, 50),
           land.share(m.mix_at(100, 50), 1), m.hole(81, 81), m.hole(83, 81));
    m.begin();
    m.raise({100, 0, 50}, 20, 5);
    land.Stroke *s = m.end();
    printf("raised: %.1f", m.height(100, 50));
    m.swap(s);
    s.free();
    printf(", undone: %.1f\n", m.height(100, 50));
    return 0;
}
```
```output
4 levels, 25.0 high at 100, rock 0.47, hole 1 0
raised: 30.0, undone: 25.0
```

## pieces

A world too large for memory, in pieces (squares of the ground): those
around the camera, or each player, are loaded by threads, put into the
world a little each frame, dropped when it's gone from there, within a
memory limit. What's in a piece is yours: three functions say how one is
loaded, shown and dropped. No GPU in it: a server too.

| | |
|---|---|
| `[Game, Block]pieces.World *w = pieces.open(&game, load, show, drop, {.size = 64, .reach = 200})` | `defer w.close();` (all dropped; NULL: no memory); `.levels` (1), `.limit_mb` (1024: what the pieces say they take, `p.bytes`), `.show_ms` (2: for shows and drops, a frame), `.threads` (2), `.fade`, `.cubes` (below) |
| `bool load(Game *g, pieces.Piece *p, Block *b)` | in a thread, several at once: read, decode (`p.level`, `p.x`, `p.z`: which; `p.at`, `p.size`: where; set `p.bytes`); false: it can't be (asked again after 10 s) |
| `bool show(Game *g, pieces.Piece *p, Block *b)` | the caller's thread, in `next`: textures, bodies, entities; false: again, for the next part of it (`p.step`: 0, 1, ...) |
| `void drop(Game *g, pieces.Piece *p, Block *b)` | the caller's thread: all of it freed (also one loaded, never shown: `p.step` 0); what changed can be saved here |
| `void turn(Game *g, pieces.Piece *p, Block *b, bool on)` | after the settings, if wanted: a piece is visible from now on, or hidden (its entities on, off) |
| `w.see(pos)`, `w.next()` | each frame: `see` for each camera or player (a fast car: also where it will be in two seconds), then one `next` (never waits for a load) |
| `w.visible` | a list: `w.visible[i].data`, `.piece`, `.fade`: what to draw |
| `w.finish()` | waits till all is there: a loading screen, a teleport |
| `w.at(x, z)` | the data there, NULL if it isn't ready (`w.at(x, z, level, y)`) |
| `w.reload(x, z)` | dropped and loaded again: its file was saved |
| `w.ready`, `w.wanted`, `w.loading`, `w.failed`, `w.used`, `w.fits` | to look at; `fits`: how much of the reach the limit lets be there (1: all) |

Levels: a piece of level 1 is one simpler thing (one mesh of all its houses,
no bodies) for four pieces of level 0, a level 2 one for four of those; each
level reaches twice as far as the one before. The simpler one is shown until
all four are ready and stays under them, and the last level's are loaded
before all others, so nothing is missing unless even those come too late. When
what's near doesn't fit the limit, every level reaches less far, evenly.

`.fade = 0.4f` (seconds): no popping. While the four take over, both they and
the simpler one are in `w.visible`, each with its `.fade`; so are those at the
edge of the reach as they come and go. A paint function that begins with
`gfx.fade(c, fade)` (`fade` an argument of its own) draws that part of its
pixels, no blending needed; the two together are exactly all of them. `turn`
is called for each as it becomes visible or stops, so both can be on for that
long. `w.finish()` and a teleport skip the fades.

`.cubes = true`: cut in height too, for floors above each other and caves:
piece (`p.x`, `p.y`, `p.z`), `size` high, eight for one of the next level; how
near counts the height. Else a piece is as high as the world (`p.y` 0).

```c
#include <stdio.h>
#import std/pieces

struct Block { int trees; };
struct Game { int planted; };

bool load(Game *g, pieces.Piece *p, Block *b) {
    b.trees = p.level == 0 ? 10 : 1;             // (a game: from p's file)
    p.bytes = 1000;
    return true;
}
bool show(Game *g, pieces.Piece *p, Block *b) {
    g.planted += b.trees;
    return true;
}
void drop(Game *g, pieces.Piece *p, Block *b) { g.planted -= b.trees; }

int main(void) {
    Game game = {};
    [Game, Block]pieces.World *w = pieces.open(&game, load, show, drop, {.size = 50, .reach = 40, .levels = 3});
    if (!w) return 1;
    w.see({75, 0, 75});
    w.finish();
    int[3] by = {};
    for (size_t i = 0; i < w.visible.len; i++) by[w.visible[i].piece.level]++;
    printf("visible: %d near, %d farther, %d far; %d of %d ready\n", by[0], by[1], by[2], w.ready, w.wanted);
    printf("here %d, far away %d\n", w.at(75, 75) != NULL, w.at(5000, 75) != NULL);
    w.close();
    printf("%d left\n", game.planted);
    return 0;
}
```
```output
visible: 16 near, 8 farther, 5 far; 36 of 36 ready
here 1, far away 0
0 left
```

## vec

`#import std/vec as _` for short names. `vec2 vec3 vec4` (float),
`[double]vec3`, `[int]vec4`; `mat2 mat3 mat4` (column-major: `m[i]` is a
column); `quat`. Plain C layout (vec3 is 12 bytes).

| | |
|---|---|
| arithmetic | `+ - * /` item by item, with a number too; `== !=` whole value |
| products | `v @ w` dot, `m @ v`, `a @ b` matrix product |
| swizzles | `v.xy`, `v.zyx`, assignable: `v.xy = w.yx` |
| functions | `length`, `length_sq`, `distance_sq`, `normalize` (0 for 0), `normalize_len(v, &len)`, `cross`, `mix` (`(1 - t) a + t b`), `clamp`, `less(a, b)` |
| matrices | `identity()`, `translate`, `scale`, `rotate(axis, angle)`, `look_at`, `perspective` (far 1e30 or `INFINITY`: no far plane), `perspective_reversed` (reverse-Z: depth 1 at near, 0 at far; with a float depth and a GREATER test, precise far away), `ortho` |
| quaternions | `quat_identity()`, `quat_axis`, `quat_angles`, `quat_mul`, `quat_inv_mul`, `quat_rotate`, `quat_inv_rotate`, `quat_conj`, `quat_normalize`, `quat_mat3`, `quat_mat4`, `nlerp`, `slerp` |
| transforms | `vec.transform {p, q}` (a place and a turn): `transform_point(t, v)`, `transform_inv_point`, `transform_mul(a, b)` (b, then a), `transform_inv_mul`, `transform_inverse`, `transform_identity()` |

The arithmetic is Box3D's, in its order (std/physics/rigid runs on it:
the same bits): a dot product adds from the first product, `quat_rotate`
is `v + 2 u x (u x v + w v)`. A C function's result beside a vector
(`v * sqrtf(x)`) is taken for a number.

```c
#include <stdio.h>
#import std/vec as _

int main(void) {
    vec3 v = {1, 2, 3};
    vec3 w = v * 2 + v;                      // {3, 6, 9}
    float d = v @ w;
    v.xy = w.zx;
    mat4 m = identity();
    vec4 p = m @ (vec4){1, 2, 3, 1};
    printf("%g %g %g %g %g %d\n", d, v.x, v.y, length(cross(v, v)), p.w, v == w);
    return 0;
}
```
```output
42 9 3 0 1 0
```

## simd

Four floats in one register: SSE2 on x86 / x64, NEON on 64-bit ARM, plain C
elsewhere (`-DSTD_SIMD_SCALAR`: plain C anywhere, to test it). The same
numbers on every platform: no fused multiply-add. `#import std/simd as _`
for short names.

| | |
|---|---|
| `f32x4` | `zero`, `splat(x)`, `set(a, b, c, d)`, `load(p)` / `store(p, v)`; `add sub mul div sqrt min max neg abs`, `mul_add(a, b, c)` (a + b c), `atan2` |
| masks | `lt gt eq` (a lane all 1 bits where true), `and or and_not`, `blend(a, b, m)` (b where m), `any_true`, `all_zero`, `move_mask` (a bit per lane) |
| `f32x3` | one 3D vector: `load3(p)`, `splat3`, `x3 y3 z3`, `add3 sub3 mul3 div3 min3 max3 abs3`, `dot3`, `cross3`, `any_lt3`, `all_le3`, ... |
| `vec3x4` | four 3D vectors, `.x .y .z` each an `f32x4`: `load_vec(xs, ys, zs)`, `splat_vec(v)`, `add_vec`, `sub_vec`, `scale(s, a)`, `add_scaled(a, s, b)`, `dot`, `cross` |

```c
#include <stdio.h>
#import std/simd as _

int main(void) {
    float a[4] = {1, -2, 3, 4}, b[4] = {4, 5, -6, 8}, o[4];
    f32x4 x = load(a), y = load(b);
    f32x4 m = lt(x, y);                          // lanes 0, 1, 3
    store(o, blend(x, mul_add(x, y, x), m));     // x + y x where x < y
    printf("%g %g %g %g, mask %d\n", o[0], o[1], o[2], o[3], move_mask(m));
    return 0;
}
```
```output
5 -12 3 36, mask 11
```

`std/simd8`: the same operations eight wide (`f32x8`, `vec3x8`; `set`
takes 8, `transpose` is 8 x 8), the same bits. AVX2 on x64 (gcc, clang,
MSVC): each function is `__attribute__((target("avx2")))` (nothing on
MSVC), so a program built without `-mavx2` has them; call them only from
a function marked the same way, and only where the CPU has AVX2
(`collision.is_avx2_available()`). Elsewhere (other CPUs,
`-DSTD_SIMD_NO_AVX2`): plain C. std/physics/rigid's contact solver runs
8-wide on it where it can (the same results, ~4% faster).

## ode

Stepping a system through time, for any number of bodies: the state is
arrays you own (positions, velocities), their items `float`, `double` or a
`vec` vector. Your function fills the accelerations (or the rates of
change) for the whole array at once; `c` is anything it needs. One
`ode.Work` per system keeps scratch arrays between steps (`w.forget()`
after you move a body yourself).

| function | for | your function's calls a step | error | use |
|---|---|---|---|---|
| `ode.euler(&w, c, f, x, v, t, dt)` | motion | 1 | ~dt | the cheapest; games |
| `ode.verlet(...)` | motion | 1 | ~dt² | energy kept over long runs: orbits, molecules, games |
| `ode.yoshida4(...)` | motion | 3 | ~dt⁴ | accurate orbits |
| `ode.rk4(&w, c, f, y, t, dt)` | `y' = f(t, y)` | 4 | ~dt⁴ | accurate, fixed step |
| `ode.rk45(&w, c, f, y, t, t_to, rtol, atol)` | `y' = f(t, y)` | ~6 | held under rtol, atol | science: steps picked, error stated; false if it can't (a blow-up) |

Motion: `void f(C *c, S t, const V x[..], const V v[..], V a[..])`;
`y' = f`: `void f(C *c, S t, const V y[..], V dy[..])` (S: the type of t
and dt).

```c
#include <stdio.h>
#import std/ode
#import std/math

struct Spring { double k; };

// the accelerations at x: each body pulled back to 0
void pull(Spring *s, double t, const double x[..], const double v[..], double a[..]) {
    for (size_t i = 0; i < a.len; i++) a[i] = -s.k * x[i];
}

int main(void) {
    Spring s = {4};                          // x'' = -4 x: x = x0 cos(2 t)
    double[] x = {1, 2}, v = {0, 0};
    [double]ode.Work w = {};
    defer w.free();
    double dt = 0.001;
    for (int k = 0; k < 1000; k++) ode.verlet(&w, &s, pull, x, v, k * dt, dt);
    printf("%.4f %.4f (exact %.4f), %zu calls\n", x[0], x[1], math.cos(2.0), w.evals);
    return 0;
}
```
```output
-0.4161 -0.8323 (exact -0.4161), 1001 calls
```

## physics/articulated

Bodies joined into a tree in reduced coordinates: each joint's own
angles and positions, so joints hold exactly (nothing to drift apart).
Featherstone's algorithms: ABA (accelerations from forces, O(n)), RNEA
(forces from accelerations), CRBA (the mass matrix). Double by default
(`[float]articulated.Tree` for float); stepped by std/ode (`t.step(y, dt)`:
rk4; `t.advance(y, t0, t1, rtol)`: rk45, its error held). Springs,
drives (motors with their controller) and hard limits on the joints;
balls and points on the links that walls stop, with friction. Limits
and contacts are met at their times (found to `t.tolerance`), bounce by
Newton's law through the whole tree, push as much as is needed while
resting, and stick or slide in the friction cone (a slide's stop is
found at its time too). Loops closed by `t.join`.

| | |
|---|---|
| `articulated.Tree t = articulated.tree(gravity);` | `t.free()` |
| `int i = t.add(parent, type, axis, at, body)` | a link on its parent (-1: the base); types `REVOLUTE`, `PRISMATIC` (q 1, v 1), `SPHERICAL` (a quaternion: q 4, v 3), `FREE` (position and quaternion: q 7, v 6) |
| `articulated.at(p)`, `at_turned(p, q)` | the joint's frame in the parent's |
| `articulated.body(m, center, inertia)` | also `point_mass(m, center)`, `box_body(m, half)`, `sphere_body(m, r)` |
| `[double]list.List y = t.state();` | positions (`t.q_count()`), then speeds (`t.v_count()`); `t.q_of(i)`, `t.v_of(i)` |
| `t.tau[k]`, `t.damping[k]` | forces on the speeds (yours) |
| `t.spring(i, stiffness, rest)` | `-stiffness (q - rest)` on a `REVOLUTE` or `PRISMATIC` joint (its energy in `t.energy`) |
| `t.drive(i, {.target, .speed, .kp, .kd, .max})` | a motor: `kp (target - q) + kd (speed - qd)`, held to `max` (0: none); `kp` 0: a speed motor; `{}`: off |
| `t.limit(i, lo, hi, restitution)` | `lo <= q <= hi`, hard; restitution 0 (stays) .. 1 (all back); `t.limit_push(i)`: its force (torque) now; closing slower than `t.rest_speed`: it rests |
| `t.wall(point, normal, friction, restitution)` | the world on `normal`'s side of a plane (friction 0.5, restitution 0 if left out); a contact takes `sqrt` of the two frictions' product and the larger restitution |
| `int s = t.ball(i, center, radius, friction, restitution)` | a ball on link `i` (its frame; radius 0: a point) the walls stop; `t.box(i, half, ...)`: a box's 8 corners; `t.contact_push(s)`, `t.touching(s)` |
| `t.join(a, pa, b, pb)` | closes a loop: point `pa` on link `a` held at `pb` on link `b` (each its link's frame; `b` -1: the world), as a ball joint would (four-bar linkages, parallel robots); the state starts on it, and stays (positions and speeds put back on it each step) |
| `t.accelerations(q, qd, qdd)`, `t.inverse(q, qd, qdd, tau)`, `t.mass_matrix(q, h)` | ABA, RNEA, CRBA |
| `t.push_at(y, i, point, force, tau)` | a force on link `i` at a point in the world, added to the joints' forces `tau` |
| `t.energy(y)`, `t.momentum(y, &lin, &ang)`, `t.place(y, i)` | kept quantities; a link's frame in the world |

```c
#include <stdio.h>
#import std/physics/articulated
#import std/list

int main(void) {
    // a double pendulum: two 1 kg masses on 1 m arms
    articulated.Tree t = articulated.tree({{0, -9.81, 0}});
    defer t.free();
    int a = t.add(-1, articulated.REVOLUTE, {{0, 0, 1}}, articulated.at({{0, 0, 0}}),
                  articulated.point_mass(1, {{0, -1, 0}}));
    t.add(a, articulated.REVOLUTE, {{0, 0, 1}}, articulated.at({{0, -1, 0}}),
          articulated.point_mass(1, {{0, -1, 0}}));
    [double]list.List y = t.state();
    defer y.free();
    y[0] = 2;                                // swung up high: chaos
    double e0 = t.energy(y);
    t.advance(y, 0, 10, 1e-11);              // 10 s, rk45
    printf("energy kept: %s\n", t.energy(y) - e0 < 1e-7 && e0 - t.energy(y) < 1e-7 ? "yes" : "no");
    return 0;
}
```
```output
energy kept: yes
```

A joint with a motor and limits: an arm driven to 1 rad, stopped at 0.8.

```c
#include <stdio.h>
#import std/physics/articulated
#import std/list

int main(void) {
    articulated.Tree t = articulated.tree({{0, -9.81, 0}});
    defer t.free();
    int arm = t.add(-1, articulated.REVOLUTE, {{0, 0, 1}}, articulated.at({{0, 0, 0}}),
                    articulated.point_mass(2, {{1, 0, 0}}));        // level at q = 0
    t.drive(arm, {.target = 1, .kp = 200, .kd = 20, .max = 100});
    t.limit(arm, -1, 0.8);                   // restitution 0: it stays where it hits
    [double]list.List y = t.state();
    defer y.free();
    t.advance(y, 0, 3, 1e-10);
    printf("at %.2f rad, the limit pushing %.1f N m\n", y[0], t.limit_push(arm));
    return 0;
}
```
```output
at 0.80 rad, the limit pushing -26.3 N m
```

Contact: a ball thrown sliding along the floor starts to roll.

```c
#include <stdio.h>
#import std/physics/articulated
#import std/list
#import std/vec

int main(void) {
    articulated.Tree t = articulated.tree({{0, -9.81, 0}});
    defer t.free();
    int b = t.add(-1, articulated.FREE, {{0, 0, 0}}, articulated.at({{0, 0, 0}}),
                  articulated.sphere_body(1, 0.1));
    t.ball(b, {{0, 0, 0}}, 0.1, 0.2);        // friction 0.2
    t.wall({{0, 0, 0}}, {{0, 1, 0}}, 0.2);   // the floor
    [double]list.List y = t.state();
    defer y.free();
    y[1] = 0.1;                              // on it
    int v = t.v_of(b);                       // (a free link's speeds: its own axes)
    y[v + 3] = 2;                            // 2 m/s along x, no spin
    t.advance(y, 0, 2, 1e-12);
    [double]vec.vec3 vel = vec.quat_rotate(t.place(y, b).q, (([double]vec.vec3){{y[v + 3], y[v + 4], y[v + 5]}}));
    printf("rolling at %.6f m/s (5/7 of 2)\n", vel.x);
    return 0;
}
```
```output
rolling at 1.428571 m/s (5/7 of 2)
```

## physics/collision

Shapes and how they meet, for any solver (physics/rigid stands on it):
Box3D's collision (Erin Catto's, MIT), in c-like. Shapes:
`collision.Sphere {center, radius}`, `Capsule {center1, center2, radius}`,
`HullData` (convex: `create_hull(points, n, max)` / `destroy_hull`,
`make_box_hull(hx, hy, hz)`: a `BoxHull`, its `.base`), `MeshData`
(`create_mesh`), `HeightFieldData`, `CompoundData`. Each has
`compute_X_box(&shape, xf)` (its bounds moved by a `vec.transform`),
`ray_cast_X(&shape, &ray)` (a `CastOutput`: `hit`, `fraction`, `point`,
`normal`), `shape_cast_X`, `overlap_X`; the convex ones
`compute_X_mass(&shape, density)` (`MassData {mass, center, inertia}`).
Between any two convex (`ShapeProxy {points, count, radius}`):
`shape_distance` (GJK), `shape_cast`, `time_of_impact`. Contact points:
`collide_spheres`, `collide_capsules`, `collide_hulls`,
`collide_hull_and_sphere`, ..., `collide_triangle_and_hull` fill a
`LocalManifold` (`normal`, `points[i].point`, `.separation`).
`set_length_units_per_meter` scales its tolerances (1: meters). Its
memory is `std/physics/collision/counted`: 32-byte aligned, counted
(`counted.byte_count()`), the user's if `counted.set_allocator` gives
functions; `counted.Heap` is that memory for std's containers.

```c
#include <stdio.h>
#import std/vec
#import std/physics/space
#import std/physics/collision

int main(void) {
    collision.Sphere ball = {{0, 0, 0}, 0.5f};
    collision.MassData m = collision.compute_sphere_mass(&ball, 1000);
    space.Ray ray = {{-2, 0, 0}, {4, 0, 0}, 1};            // from x -2, 4 along x
    collision.CastOutput out = collision.ray_cast_sphere(&ball, &ray);
    printf("mass %.1f kg; the ray hits at x %.2f\n", m.mass, out.point.x);

    collision.BoxHull box = collision.make_box_hull(1, 0.5f, 0.25f);   // half sizes
    vec.transform xf = {{3, 0, 0}, vec.quat_identity()};
    space.Box b = collision.compute_hull_box(&box.base, xf);
    printf("the box from x %.1f to %.1f\n", b.lo.x, b.hi.x);
    return 0;
}
```
```output
mass 523.6 kg; the ray hits at x -0.50
the box from x 2.0 to 4.0
```

## physics/exact

Balls, boxes and walls (planes) where each contact matters, accurately:
double (or float), hard contacts (no springs, no overlap), flight
between contacts exact for balls (a box's tumbling: its angular momentum
kept, its turn stepped finely), each new contact at its time (the step
is cut there; a box's corner reaching a wall too), Newton's impact law
(pairs one after another, the fastest-closing first, all of a pair's
points at once: a row of touching balls passes a hit along, a box
landing flat lands flat), Coulomb friction with its exact cone (a disk,
not a pyramid), resting and rolling contacts solved to `w.tolerance`
(projected Gauss-Seidel), sliding-to-sticking at its time. A box's
contacts: its corners on a wall, the face it rests on clipped by the
other box's (their shared polygon), or two crossing edges; a ball on a
box: its nearest point. (A box's slide is held to ~1e-9 m at the
default step: its corners' friction turns it a hair in each step's
solve; a smaller `w.max_step` for closer.) Few bodies; std/physics/rigid
is the fast one.

| | |
|---|---|
| `exact.World w = exact.world(gravity);` | `w.free()`; `w.max_step` (1/240 s), `w.tolerance` (1e-12) |
| `int b = w.ball(at, radius, mass)` | `w.bodies[b]`: `p`, `v`, `w` (spin), `q` (turn), `restitution`, `friction` |
| `int k = w.box(at, half, mass)` | a box, half sizes along its own axes (turn it by `w.bodies[k].q`); mass 0: fixed |
| `int k = w.wall(point, normal)` | a plane (the solid side behind it): `w.walls[k].restitution`, `friction` |
| `w.advance(to_time)`, `w.step(to_time)` | to a time; one step (cut at contacts) |
| `w.energy()`, `w.momentum()`, `w.impacts` | |

A contact takes the larger restitution and the square root of the two
frictions' product.

```c
#include <stdio.h>
#import std/physics/exact
#import std/vec

int main(void) {
    // Newton's cradle: five touching balls, the first one moving
    exact.World w = exact.world({{0, 0, 0}});
    defer w.free();
    for (int i = 0; i < 5; i++) {
        int b = w.ball({{0.2 * i, 0, 0}}, 0.1, 1);
        w.bodies[b].restitution = 1;
    }
    w.bodies[0].v = ([double]vec.vec3){{1, 0, 0}};
    w.advance(1);
    for (int i = 0; i < 5; i++) printf("%g ", w.bodies[i].v.x);
    printf("\n");
    return 0;
}
```
```output
0 0 0 0 1 
```

## physics/fluid

Liquids by SPH (smoothed particle hydrodynamics, weakly compressible:
Becker and Teschner): the liquid as particles, each one's density summed
from its neighbours through Monaghan's cubic spline, its pressure from
Tait's equation (stiff: it hardly squeezes), pressure and Monaghan's
viscosity between neighbours, equal and opposite (momentum kept). Walls
are fixed particles. Each step is cut into substeps the speed of sound
allows (CFL); neighbours from physics/space's grid. Float
(`[double]fluid.Fluid` for double). Its pressure is SPH's: at 8
particles deep, 12% under rho g d (5% at 2.5 cm spacing): finer is
closer.

| | |
|---|---|
| `fluid.Fluid f = fluid.new(gravity, spacing);` | `f.free()`; `f.density` (1000), `f.sound` (25 m/s: 10 x the fastest flow), `f.viscosity` (0.05), `f.h` (1.2 x spacing) |
| `f.block(lo, hi)`, `f.particle(x, fixed)` | liquid filling a box (a particle every spacing); one particle |
| `f.box(lo, hi, layers)` | a tank (floor and four sides, open top) of fixed particles |
| `f.step(dt)` | substeps (`f.substeps`: how many it took) |
| `f.particles[i]`: `x`, `v`, `density`, `pressure`, `fixed`; `f.momentum()`, `f.energy()` | |
| `int k = f.shell(points)`, `f.ball_shell(r, layers)`, `f.box_shell(half, layers)` | a body in the liquid: fixed particles (points in its own frame; ball and box: 2 layers half a spacing inside it), before `g.start` |
| `f.move_shell(k, at, rot, vel, spin)` | puts it there, moving and turning (rad/s): each step carries it on at those (call it each step for a body of your own) |
| `f.shells[k].force`, `.torque` | the liquid's push on it over the last step (torque about its origin): buoyancy, drag; for a rigid body to feel the water |
| `fluid.Gpu g = {}; g.start(&f)` | on the GPU (false: `gpu.why()`); `g.steps(count, dt)` (each waited for), `g.load()` (back into `f.particles`), `g.free()` |
| `g.submit(dt)`, `g.wait()` | a step started, returning at once (the CPU's own work meanwhile: a frame's draws); `g.wait()` before `g.load()` or touching its lists |

On the GPU the same SPH is gathered: each substep sorts the particles by
cell there (a hashed grid: each cell's count, their running sums, each
particle to its place), so a cell's particles are side by side, and each
particle's 27 cells are split over 9 threads (their parts added in the
group's memory). `f.particles` keeps its order. Shells are placed there
from their pose each step (no `gpu.store`), and their push comes back
with `g.wait()`. Within 1 cm of the CPU's on a dam break, not the same
bits. On an integrated GPU (Vega 8): a substep about 0.8 ms for 1,400
particles, 1.1 ms for 7,500, 3 ms for 24k; 7 to 9 times one CPU thread
(24k to 108k particles). A game's pool: its cost is its substeps
(`f.sound`) times that.

A rigid body in the water (std/physics/rigid `b`, shell `k`), each frame:
`f.move_shell(k, b.position(), b.rotation(), b.linear_velocity(),
b.angular_velocity())`, the step, then `b.apply_force(f.shells[k].force,
b.position(), true)` and `b.apply_torque(f.shells[k].torque, true)` (the
water's push a step behind). Measured: a 24 cm box of half water's
density, dropped in at 5 cm spacing, floats 6 mm above its depth and bobs
within 2 mm; the force swings from step to step (SPH's pressure noise),
the box's speed with it, a few cm/s.

```c
#include <stdio.h>
#import std/physics/fluid

int main(void) {
    fluid.Fluid f = fluid.new({{0, -9.81f, 0}}, 0.04f);   // gravity, spacing
    defer f.free();
    f.box({{0, 0, 0}}, {{1, 0.6f, 0.12f}});              // a tank 1 m long
    int first = f.block({{0, 0, 0}}, {{0.2f, 0.4f, 0.12f}});   // a column of water: a dam
    for (int s = 0; s < 18; s++) f.step(1 / 60.0f);      // 0.3 s
    float front = 0;
    for (size_t i = (size_t)first; i < f.particles.len; i++) front = f.particles[i].x.x > front ? f.particles[i].x.x : front;
    printf("its front past half a meter: %s\n", front > 0.5f ? "yes" : "no");
    return 0;
}
```
```output
its front past half a meter: yes
```

## physics/ground

A `std/land` made solid in a rigid world, only near what moves (no GPU: a
server too). The triangles and holes `gfx/terrain` draws near the camera.

| | |
|---|---|
| `ground.Ground *g = ground.open(w, m)` | land `m` in `rigid.World` `w` (`defer g.close();`, before both; NULL: `ground.why()`); `{.surfaces = s}`: each layer's `collision.SurfaceMaterial` (friction, bounce), `.filter`, `.keep` (120 updates a patch stays with nothing near) |
| `g.near(at, radius)` | solid there now: before a body is added or a ray cast, and each step for a player moved by casts |
| `g.update()` | before each `w.step`: the ground under what moved made solid, that under nothing let go; made ahead by a thread (the step waits only for what's needed at once); the same steps, the same world, bit for bit |

A ray's or contact's `user_material_id` is the layer there (0 to 7). Things
roll over the patches' seams as over one ground (`collision`'s
`HEIGHT_FIELD_BESIDE`: a height field's cells that another one beside it
has).

```c
#include <stdio.h>
#import std/land
#import std/physics/ground
#import std/physics/rigid
#import std/vec

int main(void) {
    static float heights[129 * 129];
    for (int z = 0; z <= 128; z++) {
        for (int x = 0; x <= 128; x++) heights[z * 129 + x] = 0.25f * (float)x;
    }
    if (!land.save("slope.land", {.w = 128, .h = 128, .cell = 1}, heights)) return 1;
    defer remove("slope.land");
    land.Map *m = land.open("slope.land");
    if (!m) return 1;
    defer m.close();
    rigid.World w = rigid.new_world({0, -9.81f, 0});
    defer w.destroy();
    ground.Ground *g = ground.open(w, m);
    defer g.close();
    rigid.Body ball = w.add(rigid.solid(rigid.ball(0.5f), {100, 27, 60}, 1));
    g.near(ball.position(), 2);
    for (int f = 0; f < 180; f++) {
        g.update();
        w.step(1 / 60.0f);
    }
    vec.vec3 at = ball.position();
    printf("rolled down: %d, on the ground: %d\n", at.x < 95, at.y - m.height(at.x, at.z) < 0.6f);
    return 0;
}
```
```output
rolled down: 1, on the ground: 1
```

## physics/particles

Forces on point masses, each adding to an acceleration array: call them
from your force function, step it with [`ode`](#ode). Points of any `vec`
type, masses of any number type (an empty `m`: each 1).

| call | adds | cost |
|---|---|---|
| `particles.nbody(a, x, m, G, soft, threads)` | every body's pull on every other, exact Newton (`soft` > 0: no blow-up at close passes) | n² (threads at n ≥ 1024) |
| `particles.nbody_gpu(a, x, m, G, soft)` | the same on the GPU; false if there is none (then `nbody`) | n², 23x 8 cores at 10⁴ bodies, 32x at 5·10⁴ (an integrated GPU) |
| `particles.nbody_tree(a, x, m, G, soft, theta, threads)` | Barnes-Hut: far groups pull as one; `theta` 0 exact, 0.5 (default) 0.2% typical error, 1 rougher | n log n: 10⁵ bodies 0.34 s on 8 cores (direct 16 s) |
| `[vec.vec3, float]particles.GpuNbody g` | the bodies kept on the GPU, Verlet there: `g.start(x, v, m, G, soft)`, `g.steps(count, dt)`, `g.load()` (x, v back), `g.store()` (changed here), `g.free()` | no copies between steps |
| `particles.uniform(a, g)` | one constant acceleration | n |
| `particles.drag(a, v, k)` | `-k v` | n |
| `particles.springs(a, x, v, m, s)` | `particles.Spring {i, j, rest, k, damp}` each | springs |

Which gravity: up to a few thousand bodies `nbody` (exact, as quick);
with a GPU `nbody_gpu` up to ~10⁵; past that, or past ~10⁴ without a GPU,
`nbody_tree`.

Measures, to check a simulation (no outside force: energy and momentum
stay): `kinetic(v, m)`, `potential(x, m, G, soft)` (nbody's), `momentum(v,
m)`, `center(x, m)`. `particles.clear(a)` zeroes `a` first.

```c
#include <stdio.h>
#import std/physics/particles
#import std/ode
#import std/vec

struct Sky { double[..] m; };

void gravity(Sky *s, double t, const vec.vec2 x[..], const vec.vec2 v[..], vec.vec2 a[..]) {
    particles.clear(a);
    particles.nbody(a, x, s.m);              // G = 1
}

int main(void) {
    double[] m = {1000, 1};                  // a sun and a planet
    Sky sky = {m};
    vec.vec2[] x = {{{0, 0}}, {{10, 0}}}, v = {{{0, 0}}, {{0, 10}}};   // a circle: v = sqrt(G M / r)
    double e0 = particles.kinetic(v, m) + particles.potential(x, m);
    [vec.vec2]ode.Work w = {};
    defer w.free();
    for (int k = 0; k < 1000; k++) ode.verlet(&w, &sky, gravity, x, v, k * 0.01, 0.01);
    double e1 = particles.kinetic(v, m) + particles.potential(x, m);
    double drift = (e1 - e0) / e0;
    printf("distance %.1f, energy kept: %s\n", vec.distance(x[0], x[1]), drift * drift < 1e-8 ? "yes" : "no");
    return 0;
}
```
```output
distance 10.0, energy kept: yes
```

## physics/rigid

Three solvers for bodies, each for its own job (`tests/std_physics_known`
puts the same known answers to them):

| | what | cost | how exact |
|---|---|---|---|
| `physics/rigid` | many bodies, contacts, joints: games, scenes | fast (thousands, threads) | roughly: soft contacts (springs), fixed substeps; a pendulum's period within 1%, a top's precession within 20%; Newton's cradle: not (the hit spreads) |
| `physics/articulated` | bodies in a tree on joints, no contact: robots, mechanisms, pendulums, tops | O(n) a step, double | to a tolerance: no drift; energy and momentum kept to 1e-9 |
| `physics/exact` | few balls and walls where each contact matters: billiards, the cradle, rolling | small scenes, double | impacts at their times, Newton's law, the exact friction cone: to 1e-9 and better |

Rigid bodies in 3D (float), on [Box3D](https://github.com/erincatto/box3d)
(Erin Catto's engine, MIT), in c-like (`std/physics/rigid/SOURCE.md`); its
general parts are physics/space (boxes, the tree) and physics/collision
(shapes, casts, contact points).

The easy way in: `rigid.World w = rigid.new_world(gravity, threads)`
(threads 0: one a core, up to 8), `rigid.Body b = w.add(rigid.solid(shape,
pos, mass))` (mass 0: static), `w.step(dt)` (a fixed dt; 4 substeps, or
`w.step(dt, n)`), `w.destroy()`. Shapes: `rigid.ball(r)`,
`rigid.cuboid(half)`, `rigid.pill(half_length, r)` (a capsule along y),
`rigid.convex(hull)` (`collision.create_hull(points, n, max)`; the world
keeps a copy). A solid's fields before `add`: `pos`, `rot` (a
quaternion), `vel`, `spin`, `friction` (0.6), `restitution` (0), `events`
(its contacts in `w.contact_events()`). Joints by a place in the world:
`w.hinge(a, b, anchor, axis)` (a `rigid.RevoluteJoint`: `j.angle()`,
`enable_motor`, `enable_limit`, ...), `w.ball_joint(a, b, anchor)`,
`w.weld(a, b, anchor)`.

What `add` gives is Box3D's body, and all of Box3D's API is there in
c-like names, called on its handles (`rigid.World`, `Body`, `Shape`,
`Joint` and each kind of joint, `Contact`): `b.position()`, `rotation()`,
`linear_velocity()`, `angular_velocity()`, `b.set_transform(p, q)`,
`set_linear_velocity`, `apply_force`, `mass()`, `b.set_friction(f)` (all
its shapes); `w.set_gravity(g)`, `w.cast_ray(...)`, `w.contact_events()`;
made from defs: `w.create_body(&def)` (`rigid.default_body_def()`),
`b.create_sphere_shape(&def, &sphere)`, hulls, capsules, meshes, height
fields; `w.create_revolute_joint(&def)` gives a `rigid.RevoluteJoint`
(`j.set_spring_hertz(5)`), ...; `x.destroy()`. One name, a version for
each handle: `b.position()` and `s.position()` are a body's and a
shape's.

`w.enable_gpu(true)`: the solver's substeps on the GPU (std/gpu, Vulkan)
in steps with only convex contacts (no joints, no meshes: those steps
stay on the CPU), each graph color one dispatch; within a millimeter of
the CPU's results (not the same bits), `w.gpu_works()` false where it
can't run. Opt-in and not yet faster: on an integrated GPU (Vega 8) a
5,050-box pyramid takes 36 ms a step against one CPU thread's 24.

Box3D's solver is "soft step" (substeps, soft contacts, warm starting):
stacks stand and sleep; continuous collision, a broad phase, the same
results on every platform. Measured (8 cores, `-release`): a pyramid of
820 boxes, 0.9 ms a step settling, 0.2 ms standing; 5,050 boxes, 12.0 ms
(Box3D's own build the same; with AVX2 11.0). Each contact is a spring: a
tall stack sags under its weight (100 rows: 69 cm at the default 30 Hz);
stiffer holds it (`w.set_contact_tuning(120, 10, 3)` and 16 substeps: 4
cm). `examples/pyramid.c-l` measures it.

```c
#include <stdio.h>
#import std/physics/rigid
#import std/vec

int main(void) {
    rigid.World w = rigid.new_world({{0, -9.81f, 0}});
    defer w.destroy();
    w.add(rigid.solid(rigid.cuboid({{10, 0.5f, 10}}), {{0, -0.5f, 0}}, 0));   // the ground (static)
    rigid.Solid s = rigid.solid(rigid.ball(0.5f), {{0, 3, 0}}, 1);
    s.vel = (vec.vec3){{2, 0, 0}};
    rigid.Body ball = w.add(s);
    for (int f = 0; f < 300; f++) w.step(1 / 60.0f);
    float y = ball.position().y;
    printf("on the ground: %s, rolling: %s\n", y > 0.49f && y < 0.51f ? "yes" : "no",
           ball.linear_velocity().x > 0.1f ? "yes" : "no");
    return 0;
}
```
```output
on the ground: yes, rolling: yes
```

## physics/scene

The solvers in one scene: a rigid world (`s.rigid`, std/physics/rigid:
boxes, balls, stacks) and articulated trees (robots, arms, machines)
that touch. A shape on a link is a kinematic body in the rigid world
that follows the link (sent to its place each step); what the rigid
bodies push it with goes back to the tree as forces on its joints
(`J^T f`, one step behind). An arm pushes a box and feels it; a platform
lifts a box and sags under both weights. Soft bodies (std/physics/soft
worlds) meet the rigid bodies coupled to them: each a collider in the
soft world, moved with its body, pushed back and turned by the points
within the soft step (its mass and inertia shared at each contact), and
the points' push given to the body (a force and a torque, one step
behind). A ball thrown at a jelly is stopped and pushes it on (momentum
kept), a crate stands on a jelly, a cloth drapes over a box.

| | |
|---|---|
| `scene.Scene s = scene.new(gravity, threads);` | `s.free()`; `s.rigid`: its rigid.World (add bodies to it); `s.substeps` (4) |
| `int k = s.tree(&t, &y)` | articulated tree `t` and its state `y` (yours, kept) in the scene |
| `s.shape(k, link, geometry, at, friction)` | a shape on the link (`rigid.ball(r)`, `cuboid(half)`, `pill`, `convex`; `at` in the link's frame): its rigid.Body |
| `int j = s.soft(&w)` | soft world `w` (yours, kept) in the scene: it steps with it (its own substeps) |
| `s.couple(j, body, geometry, friction)` | rigid body `body` meets `w`'s points: a collider of its shape (`rigid.ball`, `cuboid`, `pill`: the geometry it was made with; a hull: -1, not yet): its number in `w` |
| `s.step(dt)` | the trees (rk4, `s.substeps` steps, with the last pushes), the shapes to their links, the soft worlds (their colliders where their bodies are), their pushes onto the bodies, the rigid world |

```c
#include <stdio.h>
#import std/physics/scene
#import std/physics/rigid
#import std/physics/articulated
#import std/list

int main(void) {
    scene.Scene s = scene.new({{0, -9.81f, 0}}, 1);
    defer s.free();
    // a 5 kg platform on a slide, a drive holding it at 1 m; a 2 kg box on it
    articulated.Tree t = articulated.tree({{0, -9.81, 0}});
    defer t.free();
    int lift = t.add(-1, articulated.PRISMATIC, {{0, 1, 0}}, articulated.at({{0, 0, 0}}),
                     articulated.box_body(5, {{0.5, 0.05, 0.5}}));
    t.drive(lift, {.target = 1, .kp = 2000, .kd = 200});
    [double]list.List y = t.state();
    defer y.free();
    y[0] = 1;
    int k = s.tree(&t, &y);
    s.shape(k, lift, rigid.cuboid({{0.5f, 0.05f, 0.5f}}), {{0, 0, 0}});
    s.rigid.add(rigid.solid(rigid.cuboid({{0.2f, 0.2f, 0.2f}}), {{0, 1.25f, 0}}, 2));
    for (int f = 0; f < 300; f++) s.step(1 / 60.0f);
    printf("the platform at %.4f m (kp (1 - q) = 7 kg x g)\n", y[0]);
    return 0;
}
```
```output
the platform at 0.9657 m (kp (1 - q) = 7 kg x g)
```

## physics/soft

Soft bodies by XPBD (extended position-based dynamics, small steps):
points with masses, rods between them that keep a distance (compliance 0:
stiff; else 1 / stiffness: a spring), tetrahedra that keep their volume,
walls and balls the points stay out of, with friction. Each step is cut
into `s.substeps` (20), each constraint solved once a substep: its
stiffness doesn't depend on the step, and it barely damps. Float
(`[double]soft.World` for double).

Compliance α (m/N) is 1 / stiffness: a rod stretches α times the force
on it (a mass m hanging: α m g). It acts as that spring (point masses m
swinging at 1 / sqrt(α m) rad/s, whatever the substeps) while α is well
over h² / m, h the substep (dt / `s.substeps`: at 1/60 s and 12
substeps, h² is 1.9e-6); under that, a rod is as stiff as the substeps
make it, and more substeps make it stiffer. A collider moved by you
(`s.move`) pushes with whatever force it takes: soft rods let it press
points far into a body. Rods are solved in their points' order (`step`
sorts new ones by their first point): solved in the order made, a
cloth's bending rods after its stiff ones fed it energy till it flew
apart. `examples/curtain.c-l`: a doorway's two panels (bending, air,
self-collision, tethers) and a capsule walking through them.
Costs: the points are met with colliders 32 at a time, a collider only
where its bounds (moved over a substep) touch theirs, so a collider far
from the points costs a box test per 32 points; self-collision costs a
pass over its few pairs a substep, and a grid only when the points have
moved (605 points, 15 substeps, a capsule walking through: 2.3 ms a
step on a Ryzen laptop, 2.5 with self-collision).

| | |
|---|---|
| `soft.World s = soft.world(gravity);` | `s.free()`; `s.substeps` (20), `s.damping` (per second, 0), `s.thickness` (the points kept this far out of walls and colliders, 0), `s.max_speed` (0: any) |
| `int i = s.point(x, mass)` | mass 0: pinned; `s.points[i]`: `x`, `v`, `inv_mass`, `damping` (its own, per second; 0: the world's: a cloth's air drag beside a jelly) |
| `s.rod(i, j, compliance)`, `s.tet(i, j, k, l, compliance)` | a distance kept; a volume kept |
| `s.wall(point, normal, friction)` | a floor, a side: the half-space behind it |
| `int k = s.ball(center, r, friction)`, `s.capsule(center, half_length, r, friction)` (along its y), `s.box(center, half, friction)` | colliders, met in every substep; friction against their surface's own move |
| `s.move(k, at, rot, vel, spin)` | a collider moved: through each step it goes on at its speeds (call it each step for a rigid body or a character) |
| `s.colliders[k].inv_mass`, `.inv_inertia` | 0 (the default): it moves as told, whatever it pushes (a character); else 1 / its mass and moment of inertia: the points push it back and turn it within the step (a body: a light crate isn't thrown off a heavy jelly; std/physics/scene sets them) |
| `s.colliders[k].force`, `.torque` | the points' push on it over the last step (torque about its center): a character slowed by a curtain, a box carrying a jelly's weight |
| `s.rope(a, b, n, mass, c)`, `s.cloth(corner, n, m, spacing, mass, c)`, `s.jelly(lo, hi, n, mass, c)` | made of points, rods (cloth: along, across, diagonal; and its triangles), tetrahedra (jelly: 5 a cell): the first point's index |
| `s.bend(first, n, m, compliance)` | a cloth's bending: rods between points two apart (without: it folds sharp, like thin paper) |
| `s.air` (1.2: air's density; 0 none), `s.wind`; `s.tri(i, j, k)` | the air on each triangle along its normal (drag, half rho A v²): cloth swings and settles on the air; a flag in the wind |
| `s.self_radius` | points kept twice this apart, unless a rod joins them: folds that don't pass through each other. The pairs that may meet are found again only when a point has moved over r since (a cloth at rest: never); then checked each substep |
| `s.tether(i, anchor)`, `s.tether_all(first, count)` | a point kept no farther from another than now; each point to its nearest pinned one (after pinning): a hanging cloth never longer than it is, at any substeps |
| `s.step(dt)`, `s.energy()`, `s.volume()` | |

```c
#include <stdio.h>
#import std/physics/soft
#import std/vec

int main(void) {
    soft.World s = soft.world({{0, -9.81f, 0}});
    defer s.free();
    s.ball({{0, 0, 0}}, 0.5f, 0.8f);                       // a ball, its friction
    int first = s.cloth({{-0.7f, 0.8f, -0.7f}}, 15, 15, 0.1f, 0.01f);   // 1.4 m, 10 g a point
    for (int f = 0; f < 300; f++) s.step(1 / 60.0f);
    printf("the cloth's middle at %.2f m: on the ball\n", s.points[first + 7 * 15 + 7].x.y);
    return 0;
}
```
```output
the cloth's middle at 0.50 m: on the ball
```

## physics/space

Which points are near which: `[P]space.Grid` (P your points' type: `vec2`,
`vec3`, `[double]vec3`, ...) puts them in cells of one side, any extent.
Build it again each step (O(n)); then `g.near(p, r, &found)` (indices
within r of p) and `g.pairs(r, &pairs)` (each pair within r once,
`space.Pair {a, b}`). Make the cell about the radius you ask with. For
neighbours of one size (touching particles, a fluid's, similar bodies):
100,000 points with ~30 neighbours each, all pairs in 78 ms, every pair
checked 8.8 s.

```c
#include <stdio.h>
#import std/physics/space
#import std/vec
#import std/list

int main(void) {
    vec.vec2[] pts = {{{0, 0}}, {{0.5f, 0}}, {{3, 3}}, {{3.2f, 3}}, {{9, 9}}};
    [vec.vec2]space.Grid g = {};
    defer g.free();
    g.build(pts, 1.0);                       // cells of side 1
    [space.Pair]list.List pairs = {};
    defer pairs.free();
    g.pairs(1.0, &pairs);                    // within 1 of each other
    [uint32_t]list.List near = {};
    defer near.free();
    g.near((vec.vec2){{3, 2.5f}}, 1.0, &near);
    printf("%zu pairs, %zu near (3, 2.5)\n", pairs.len, near.len);
    return 0;
}
```
```output
2 pairs, 2 near (3, 2.5)
```

Boxes, and a tree of them for things of any size (Box3D's dynamic tree,
which rigid's broad phase stands on): `space.Box {lo, hi}` (`make(points, n,
radius)`, `merge`, `add_point`, `inflate`, `transform(xf, box)`,
`contains`, `overlaps`, `center`, `extents`, `area`, `perimeter`,
`closest_point`, `enlarge`, `overlap` (by pointer, SIMD)),
`space.Ray {origin, translation, max_fraction}`, `space.BoxCast {box,
translation, max_fraction}`. `#import std/physics/space/bvh`:
`bvh.Tree t = bvh.create(n)`, `t.add(box, category, data)` (an id),
`t.move(id, box)`, `t.remove(id)`; `t.query(box, mask, all_bits, fn, ctx)`
(`fn(id, data, ctx)`: true goes on), `t.ray_cast(&ray, mask, all_bits, fn,
ctx)` (`fn` returns the ray's new fraction: 0 stops, less clips it),
`t.box_cast`, `t.query_closest(point, ...)`, `t.rebuild(full)` (a better
tree after many moves), `t.free()`. A box counts if its category & mask
isn't 0.

```c
#include <stdio.h>
#import std/physics/space
#import std/physics/space/bvh

bool found(int id, uint64_t data, void *ctx) {
    printf("box %d (data %d)\n", id, (int)data);
    (void)ctx;
    return true;
}

int main(void) {
    bvh.Tree t = bvh.create(16);
    defer t.free();
    for (int i = 0; i < 5; i++) {
        float x = 2.0f * (float)i;
        t.add((space.Box){{x, 0, 0}, {x + 1, 1, 1}}, ~0ull, (uint64_t)(10 * i));
    }
    t.query((space.Box){{3.5f, 0, 0}, {6.5f, 1, 1}}, ~0ull, false, found, NULL);
    return 0;
}
```
```output
box 2 (data 20)
box 3 (data 30)
```

## crypto

From formally verified C, vendored unchanged (each `native/SOURCE.md`
says the version and what's proved); c-like's interface on top.

```c
#import std/crypto/mlkem

uint8_t pk[mlkem.PUBLIC_768], sk[mlkem.SECRET_768];   // the size picks 512 / 768 / 1024
mlkem.keypair(pk, sk);                                // false: a wrong size, no randomness
uint8_t ct[mlkem.CIPHERTEXT_768], bob[mlkem.SHARED];
mlkem.encaps(ct, bob, pk);                            // send ct; bob: the secret
uint8_t alice[mlkem.SHARED];
mlkem.decaps(alice, ct, sk);                          // the same 32 bytes
mlkem.wipe(sk);                                       // done with it
```

A changed ciphertext still decapsulates, to a different secret (FIPS
203). The randomness is the system's (`random.os`).

```c
#import std/crypto/mldsa

uint8_t pk[mldsa.PUBLIC_65], sk[mldsa.SECRET_65];     // the size picks 44 / 65 / 87
mldsa.keypair(pk, sk);
uint8_t msg[3] = {1, 2, 3}, sig[mldsa.SIGNATURE_65];
mldsa.sign(sig, msg, sk);                             // hedged: fresh randomness mixed in
bool ok = mldsa.verify(sig, msg, pk);                 // a context (<= 255 bytes): both take one
```

Classic ones, from HACL* (proved correct, memory safe and constant time):

```c
#import std/crypto/x25519
#import std/crypto/ed25519
#import std/crypto/aead
#import std/random

uint8_t pk[x25519.KEY], sk[x25519.KEY], peer_pk[x25519.KEY], peer_sk[x25519.KEY];
x25519.keypair(pk, sk);
x25519.keypair(peer_pk, peer_sk);
uint8_t secret[x25519.SHARED];
bool fine = x25519.shared(secret, sk, peer_pk);       // false: a bad key; hash secret before use

uint8_t epk[ed25519.PUBLIC], esk[ed25519.SECRET], esig[ed25519.SIGNATURE];
uint8_t msg[3] = {1, 2, 3};
ed25519.keypair(epk, esk);
ed25519.sign(esig, msg, esk);
bool signed_ok = ed25519.verify(esig, msg, epk);

uint8_t key[aead.KEY], nonce[aead.NONCE];             // a nonce never twice with one key
random.os(key);
random.os(nonce);
uint8_t sealed[3 + aead.TAG], back[3];
aead.seal(sealed, msg, key, nonce);                   // ciphertext, then a 16-byte tag
bool opened = aead.open(back, sealed, key, nonce);    // false: changed or forged
```

Each has `wipe(p)` for secrets you're done with. No RSA: none of the
verified libraries has one.

## GPU, window, graphics

These need Vulkan to run and `glslc` to build (the Vulkan SDK on Windows).
**[gpu.md](gpu.md) is the guide to them, step by step**; the table below is
the full list. See also the whole programs in `examples/` (`make examples`): `triangle` (the
smallest draw), `texture`, `cube`, `window` (a lit cube in a window),
`model` / `pbr` (glTF files), `nbody` (compute), `curtain` (cloth,
std/physics/soft).

| module | in one line |
|---|---|
| `gpu` | `gpu.run(n, f, {gpu.INDEX, a, b, out})` runs a plain c-like function per item on the GPU; `gpu.draw(...)` rasterizes; a run's or draw's values (its arguments that aren't slices or textures: numbers, vectors, matrices, structs) up to 64 KB (Vulkan's push constants up to 128 bytes; past that the batch copies them to a buffer, the same in GPU code); a draw costs the CPU about 2 us (its small read-only slices copied into the batch's one buffer, the same unchanged one copied once a batch; draws with the same slices and textures share one descriptor set); `gpu.texture(px, w, h)` (format `gpu.SRGB`, `gpu.R8`, `gpu.RG8`: red alone, red and green; compressed: `gpu.BC1`, `BC1_SRGB`, `BC4`, `BC5`, `BC7`, `BC7_SRGB`, encoded here; `gpu.texture_levels(format, w, h, levels)`: ready-made levels, a .ktx2 file's; `gpu.add_levels(t, format, w, h, levels)`: larger ones on top, `gpu.drop_levels(t, n)`: its n largest gone, t the same texture (its id) all along (`gfx/stream` does it as they're needed); `gpu.bytes_of(t)`, `gpu.bytes_for(format, w, h, levels)`: its memory on the GPU; `gpu.format_of(t)`; made, changed (`gpu.update`) and dropped (`gpu.drop_texture`: freed once the frames that use it are done) while the program draws, without waiting for the GPU; nothing of them kept in the program's memory: `gpu.sample` on the CPU reads the pixels back the first time), `gpu.mipmap(t)` (then `t.aniso`: 4, 0 trilinear, 16; `t.nearest`, `t.repeat`); targets `gpu.target(w, h, gpu.DEPTH)` (a depth alone, a shadow map: `gpu.sample(t, uv).x` its depth, or a `gpu.Shadow` parameter and `gpu.shadow(map, uv, z)`: 1 lit, 0 behind something nearer, 2 x 2 blended, 1 past its edges), `gpu.R11G11B10F` (HDR color in 4 bytes), `gpu.RG16F`, `gpu.R16F`; `.clip = {x, y, w, h}` (pixels outside it cut, nothing moved: a panel's contents), `gpu.Draw`'s `.area = {x, y, w, h}` (into that part of the picture, -1 .. 1 spanning it; a clear clears all, so `.keep` for the next parts), `.cull = gpu.CULL_BACK` (front: counterclockwise as drawn, y up; `CULL_FRONT`), `.depth_bias` and `.slope_bias` (shadow maps), `.depth_clamp`, `.depth_test = gpu.LESS_EQUAL` (`gpu.LESS` the default; `EQUAL`: after a depth prepass, with `.see_through`, each pixel painted once; `GREATER`, `GREATER_EQUAL`: reverse-Z, its depth cleared to 0, precise far away; `ALWAYS`; any but LESS turns `.depth` on), `.index = idx` (n indices: the corner function's `gpu.INDEX` is `idx[k]`, a shared corner run about once) and `.instances = n` (`gpu.INSTANCE` in the corner function's `{ }`: which copy; std/gfx's meshes and `draw_instanced_with` use both); in a pixel (paint) function `gpu.discard()`: no pixel there, its depth not written (a cut-out; a reflection's cut); `gpu.texture_floats(px, w, h, channels)`: float pixels (3 or 4 a pixel; light past 1, an HDR picture), kept as half floats; `gpu.update(t, px, x, y, w, h)`: new pixels for part of a texture (in order with the draws; not waited for); many textures in one draw or run (materials by index): a `const gpu.Texture texs[..]` parameter (1 to 256 plain textures, different sizes fine), `gpu.sample(texs[i], uv)` with any index (per copy, per pixel; past the end: the last), `texs.len`, `texs[i].w`; one such slice a run or draw, given to the functions it calls as it is (`blend(texs, uv)`, not a part of it); `gpu.sample_grad(t, uv, dx, dy)`: as sharp as for a pixel whose neighbors are at uv + dx and uv + dy (`gpu.ddx(uv)`, `gpu.ddy(uv)`, worked out before an `if` or a loop): textures read only where they show; where the GPU has descriptor indexing (nearly all); indirect draws (GPU-driven culling: no read-back): `gpu.Draw`'s `.indirect = args`, a stored slice (`gpu.store`) of `gpu.DrawArgs {count, instances, first, first_instance}` a `gpu.run` filled, one draw an item (`instances` 0: not drawn; `gpu.INSTANCE` counts from `first_instance`: which object), gpu.draw's n ignored (0); with `.index`, `.indirect_indexed` (`gpu.DrawIndexedArgs`, its `offset` added to each index); `.indirect_count`, a stored `uint32_t` slice: how many of them (its first; where the GPU has VK_KHR_draw_indirect_count); into any of a window, a target or a picture, told when it runs: `gpu.draw(canvas, n, corner, {...}, paint, {...}, how)`, a `gpu.Canvas` (`{.win}`, `{.tex}` or `{.px, .w, .h}`; `gfx.canvas(t)` of a `gfx.Target`); several targets in one draw (MRT: a prepass writing normals and motion, a G-buffer): `gpu.draw(gpu.targets(a, b, c, d), n, corner, {...}, paint, {...}, how)`, 2 to 4 plain targets of one size (not DEPTH, MSAA, levels or faces), paint giving a struct of one `vec.vec4` (or float: red) a target, in order; `.depth`: the first one's; it can't read one of them; pixels written by a run (a post pass, a blur with group memory, a level from the one before): `gpu.run(t, f, {gpu.X, gpu.Y, ...})` runs f once per pixel of target t (or a part: `t.level(k)`, `c.face(f)`), its value (a `vec.vec4`, or a float: red) that pixel's; sent with the draws into targets, in order, not waited for (a gpu.mark section counts it); its slices only read; it can't read the part it writes; not `gpu.SRGB`, `gpu.DEPTH` or MSAA targets (draw into those); mip levels drawn into: `gpu.target_levels(w, h, format, levels)` (0: all, down to 1 x 1; each level drawn alone, `gpu.draw(t.level(k), ...)`, read alone through `t.level(k)`: a draw into level k + 1 reading level k, a bloom chain; a draw can't read the part it draws into), `gpu.sample_level(t, uv, lod)`, `t.level(k).w`; cubes: `gpu.cube(size, format, levels)` (six faces, +x, -x, +y, -y, +z, -z, Vulkan's: face f's (u, v), u right and v down seen from inside, run along +x: (-z, -y), -x: (+z, -y), +y: (+x, +z), -y: (+x, -z), +z: (+x, -y), -z: (-x, -y); `gpu.DEPTH` too), drawn a face at a time (`c.face(f)`, `c.level(k).face(f)`), read by a `gpu.Cube` parameter: `gpu.sample_dir(c, dir)`, `gpu.sample_dir_level(c, dir, lod)` (`c.level(k)`: that level alone), a face by a `gpu.Texture` one (`c.face(f)`); a target's pixels read back without waiting: `uint32_t ticket = gpu.read(t, x, y, w, h)` (after the draws and runs into targets before it; 4-byte-pixel targets; 8 on their way at most, the oldest dropped), `gpu.read_done(ticket, px, block)` (true once the GPU has done it: px its w x h; never waits unless block); a window's frames read back (a video): `gpu.grab(win)` before `win.show()` copies that frame on the GPU as it's shown, `size_t f = gpu.grabbed(win, px)` a frame or two later gives the oldest ready one (its number, `gpu.frame`'s; 0: none ready; never waits, `gpu.grabbed(win, px, true)` does: the last one); a frame's GPU time by section (a profiler): `gpu.mark(win, "shadows")` starts a section (each draw after it, into the window or a texture, until the next mark or `win.show()`; `""`: none open; a name again: the same section; runs into textures counted too, other runs not; 32 a frame), `gpu.Time t[8]; size_t n = gpu.times(win, t, &frame)` about two frames later gives the oldest drawn frame's sections in order (`t[i].name`, `t[i].ms`: its draws' time on the GPU, not the gaps; 0: none ready; never waits); a batch used again: `b.submit()` after `b.wait()` runs the same adds (their slices read again), `b.reset()` empties it for new ones; `gpu.why()` after a false; `defer gpu.close();` |
| `window` | `window.Window *win = window.open("t", w, h); defer win.close(); while (win.next()) { ... win.show(); }`, `win.title("60 fps")`, `win.fullscreen(true)` (`win.full`), `win.lock_mouse(true)`: pointer hidden and held, `win.mouse_dx`, `win.mouse_dy` its moves each `next()` (a mouse-turned camera); `win.text`: what was typed since the last `next()` (UTF-8: the layout's characters, Shift, dead keys; none with Ctrl or Alt held; Enter, Backspace are keys); `win.repeated(k)`: went down or repeats while held (Backspace in a text field); `win.cursor(window.CURSOR_TEXT)` (`ARROW`, `TEXT`, `HAND`, `RESIZE_H`, `RESIZE_V`, `MOVE`, `CROSS`, `WAIT`, `NONE`: not shown, the mouse free to leave (a game's own pointer)); `win.clicked`: the buttons gone down since the last `next()` (`& 1`: left; also a tap let go before it, that `win.buttons`, the held ones, never shows); `win.scale`: the screen's (1 at 96 dpi, 1.5, 2; X11's Xft.dpi, Windows' own); the clipboard: `win.copy(text)`, `win.paste(&buf)` (a `str.Buf`; false: no text; X11: waits up to a second for the program that copied it); `win.dropped`: the files dropped on it since the last `next()` (`str.Str` paths; `mouse_x`, `mouse_y` where); `examples/input.c-l` tries them all; `win.grab(px)`: the pixels on the screen now (waits for them: a test's check; X11 through shared memory where it can; a video: `gpu.grab`) (X11, Win32; not macOS yet) |
| `dialog` | the system's dialogs to open files, choose where to save, or a folder, while the program goes on: `dialog.Kind kinds[2] = {{"Pictures", "*.png *.jpg"}, {"All files", "*"}};`, `dialog.Dialog *d = dialog.open({.title = "Open a picture", .kinds = kinds, .many = true, .win = win})`, `dialog.save({.name = "one.map", .folder = "maps"})`, `dialog.folder()` (every setting may be left out; NULL: `dialog.why()`); then each frame `if (d && d.done()) { ... d.paths[i] ...; d.close(); d = NULL; }` (whole paths; none: cancelled). `d.close()` earlier takes it away. `save` gives the path as typed: add your ending if it has none. Windows: its own dialog, in a thread; Linux: `zenity` or `kdialog`, one of them must be installed (Ubuntu has zenity); macOS: not yet |
| `gamepad` | gamepads, plugged in and out at any time; no window needed: `gamepad.Pads *pads = gamepad.open(); defer pads.close();`, each frame `pads.next()` once, then `gamepad.Pad *p = pads.first()` (NULL: none) or, for several players, `pads.pad[k]` (`.connected`, `.name`; a pad keeps its place). `p.left`, `p.right`: the sticks (`vec2`, right and up +, at most 1 long, 0 at rest: `pads.dead`, 0.15), `p.left_trigger`, `p.right_trigger` (0 .. 1), `p.pressed(b)` (went down since the last `next`), `p.held(b)`; `b`: `gamepad.A` (the lowest of the four, whatever is written on it), `B`, `X`, `Y`, `LB`, `RB`, `LT`, `RT`, `LS`, `RS`, `BACK`, `START`, `GUIDE`, `UP`, `DOWN`, `LEFT`, `RIGHT`, or several (`A \| B`); `p.rumble(strong, weak, seconds)`. Linux: the kernel's event devices; Windows: XInput (Xbox pads and what acts as one; a PlayStation pad needs Steam or the like) |
| `mesh` | meshes made cheaper to draw (index lists, positions; no GPU): `size_t n = mesh.simplify(dst, idx, pos, target_count, 0.01f, &err)` (levels of detail: quadric edge collapses onto existing vertices, borders kept, seams (two vertices at one place: a uv or normal seam) collapsed along themselves, both sides together, never cracked, no flips; the error a fraction of the mesh's size), `mesh.optimize_cache(dst, idx, vertex_count)` (Tipsify: the vertex cache's order), `mesh.acmr(idx, vertex_count)` (cache misses a triangle), `mesh.optimize_fetch(remap, idx)` with `mesh.remap_indices`, `mesh.remap_items` (vertices in the order they're used) |
| `gfx` | meshes, cameras, transforms on top of `gpu` (`gfx.cube()`, `gfx.draw_mesh(...)`); `cam.clip = {nx, ny, nz, d}`: a plane, nothing drawn where n . p + d < 0 (every draw with that camera: its near plane made that plane; the camera on the cut side: a water reflection's, mirrored under it); glTF's alpha MASK is a cut-out in `gfx/pbr` (`look.alpha`, `look.cutoff`: `gpu.discard()` under it), `gfx/light`'s `look.cutoff`; picking (what's under the mouse): `gfx.Picker p = gfx.picker(w, h)` (`p.drop()`), `gfx.pick_begin(&p)`, `gfx.draw_id(&p, &m, &cam, tr, id)` (ids from 1, up to 2^24 - 1; the nearest wins), `gfx.pick(&p, x, y)`, then `gfx.picked(&p, &id)` a frame or so later (never waits; `block`: it does; 0: nothing); a program's own draws: `gfx.id_color(id)`; culling: `gfx.Bounds b = m.bounds()` (a box `lo .. hi` and a sphere `center`, `radius`; `gfx.bounds_of(points)`), `b.moved(gfx.matrix(&tr))` (in the world), `gfx.Frustum f = cam.frustum(gfx.aspect(t))` (6 planes, inward; `gfx.frustum_of(view_projection)`: a light's), `gfx.visible(&f, b)`, many at once `size_t n = gfx.cull(&f, bounds, keep)` (the visible ones' indices; `gfx.cull_spheres(&f, spheres, keep)`: packed `vec4` spheres, the fastest, about 6 ns each), `gfx.sees_sphere(f, center, r)`, `gfx.sees_box(f, lo, hi)` (values: GPU code calls them, a culling `gpu.run` for indirect draws); copies whose corners move (wind in trees): `gfx.draw_instanced_moved(t, &m, &cam, tr, places, Wind, sway, wind, paint, ...)`, `sway` your GPU function `vec.vec3 sway(gfx.Corner c, vec.vec3 local, uint32_t copy, Wind w)` giving each corner's place in the world (from `c.world`, `local` its place in the mesh), `wind` a value of your type `Wind`; text: `gfx.text(screen, 10, 10, "60 fps")` (a built-in font, ASCII, any whole size, color; a char buffer works as it is), `gfx.text_width(s)`; TrueType text: `gfx/font` (below); `gfx/light` (cascaded shadows for the sun: `light.Cascades cs = light.cascades(size, n)` (n tiles of one gpu.DEPTH texture), each frame `light.fit(&cs, &cam, aspect, sun, distance)` (the view cut part log, part even; a sphere a part, steady as the camera turns, moved by whole texels), `light.cast_all(&cs, &m, tr)` (into each cascade it reaches; `cast_cascade(&cs, k, ...)`; `light.cast_all_skinned(&cs, &m, &skin, tr, center, radius)`: as posed, somewhere within radius of center in the world; `cast_all_morphed(&cs, &m, &mo, skin_or_NULL, tr, center, radius)`; `cast_all_instanced(&cs, &m, tr, places)`: each cascade the copies that reach it, in one draw; `[Wind, sway]light.cast_all_moved(&cs, &m, places, wind, reach)`: copies drawn by `gfx.draw_instanced_moved`; every caster takes a cut-out last, `..., texture, cutoff`: no shadow where its alpha is under cutoff, leaves; your own draws: `light.cascade_target(&cs, k)`, `&cs.from[k]`, `light.depth`, `light.cascade_reaches(&cs, k, center, radius)`), drawn with `light.shadowed_cascades` (`suns, eye, look, cs.map, cs.to_map, cs.spheres`), or `light.cascade_seen(world, map, to_map, spheres, fade = 0.4f)` in any paint function: pbr's `light_surface(..., seen)` (each cascade blends into the next over the outer `fade` of its radius, the last into no shadow; 0: a hard edge, a little cheaper, but it can be seen as an arc on the ground that moves with the camera); `cs.drop()`; spot and point lights' shadows in an atlas (one gpu.DEPTH texture of square tiles): `light.Atlas a = light.atlas(side, tile)` (`a.release()`), each frame `a.restart()`, `light.Tiles t = light.spot_tiles(&a, pos, dir, outer, range)` (one tile, the cone's view) or `light.point_tiles(&a, pos, range)` (six: +x, -x, +y, -y, +z, -z, a little over 90 degrees each; count 0: the atlas full), `light.cast_tiles(&a, t, &m, tr)` (`cast_tiles_skinned(&a, t, &m, &skin, tr)`, `cast_tiles_morphed`, `cast_tiles_instanced(&a, t, &m, tr, places)`, a cut-out last too), read by `light.atlas_seen(world, light_pos, a.map, a.to_map, a.rects, t)` (a point's: the face its way; out of view: lit) or `pbr.shade_atlas` (`..., a.map, a.to_map, a.rects, tiles`: light i's tiles[i]); a `gfx.Target`'s `.area`, `.depth_bias`, `.slope_bias`, `.cull`: its draws' settings; `.reverse_z = true`: its depth reversed (1 near, 0 far, a GREATER test, cleared to 0, its cameras' projections reversed: no z-fighting far away; with `cam.far = 1e30f` no far plane; `pbr.begin`'s target keeps it)), `gfx/pbr` (its pieces, for a program's own materials or lighting, GPU code: `pbr.Surface s = pbr.surface_of(c, look, base, normal, metal, occl, emis, uvs)` (glTF's material at the pixel: `world`, `normal`, `albedo`, `alpha`, `metallic`, `roughness`, `occlusion`, `emitted`), `pbr.light_surface(s, lights, sky, eye, seen)`; below them `pbr.incoming(light, world)` (`.dir` toward it, `.color` there), `pbr.direct(s, v, l, color)` (one light's Cook-Torrance), `pbr.ambient(s, v, sky)`, `pbr.ggx`, `pbr.smith`, `pbr.fresnel`, `pbr.env_brdf`, `pbr.f0_of(s)`; `pbr.shade` is `light_surface(surface_of(...))`), clustered lights (many points and spots, each pixel only the ones reaching its cell): `pbr.Clusters cl = pbr.clusters(16, 9, 24)` (tiles across, down, depth slices; `cl.release()`), each frame `pbr.cluster(&cl, &cam, aspect, w, h, lights)` (on the CPU: each light's range against the cells; a perspective camera), drawn with `pbr.shade_clustered` (`suns, lights, sky, eye, look, ..., uvs, cl.cells, cl.index, cl.view`), or `pbr.cell_of(view, pixel, world, eye)` in a program's own; image-based light: `pbr.Env env = pbr.environment(px, w, h, 256)` (an equirectangular panorama, `image.load_hdr`'s: its specular cube prefiltered by roughness, its diffuse light as 9 spherical harmonics and a small cube; `defer env.drop()`), drawn with `pbr.shade_env` (`lights, env.specular, env.diffuse, env.levels, eye, look, ...`), or a program's own: `pbr.ambient_env(s, v, env.specular, env.diffuse, env.levels)`, `pbr.light_surface_env`; `pbr.diffuse_at(&env, n)` on the CPU; `pbr.finish(&f, t, (pbr.Finish){.exposure, .tone = pbr.AGX, .bloom = b.out, .bloom_mix})` (tone maps `pbr.ACES` (the default; `pbr.end`'s), `AGX`, `NEUTRAL` (Khronos PBR Neutral), `CLAMP`; `pbr.tone(rgb, kind)` in GPU code too; `pbr.end`'s as a paint function for your own draw, into a `gpu.Batch` say: `b.draw(size, px, 6, pbr.screen_corner, {gpu.INDEX}, pbr.tone_map, {gpu.CORNER, f.hdr, exposure}, how)`); `gfx/post`: bloom, `post.Bloom b = {}; post.bloom(&b, f.hdr)` (`b.out`: the picture's light spread wide and narrow, a mip chain down (13 taps; Karis' average first: no fireflies) and back up (a tent); as bright on average as the picture; `b.drop()`; `post.Bloom b = {.quarter = true}`: starts at a quarter of the picture's size, less than half the GPU's time), auto exposure: `post.Exposure e = {.speed = 1.5f, .key = 0.18f}` each frame `post.exposure(&e, f.hdr, dt)`, then `pbr.Finish{.auto_exposure = e.now}` (the picture's average log brightness measured on the GPU, followed at speed; nothing read back; `e.drop_exposure()`), FXAA: `post.fxaa(ldr, screen)` (`ldr`: pbr.finish into a gpu.target), upscale: `post.upscale(small, screen, sharpness)` (one pass: blended up, AMD's RCAS sharpening), FSR 1: `post.Fsr u = {}; post.fsr(&u, small, screen, 0.8f)` (AMD's EASU, an edge-directed blend up that follows slants, no ringing, into `u`'s texture at the screen's size, then RCAS; `u.drop_fsr()`), `post.easu(small, screen)` (EASU alone); `gfx/model` (`model.of(&g, model.FULL, {.aniso = 16, .compress = model.COMPRESS_ALL})`: its settings, each zero the default; by default colors BC7, normal maps BC5, occlusion BC4, metallic-roughness BC1; `COMPRESS_DATA`: not the colors (faster to load), `COMPRESS_NONE`; `.cache = "folder"`: compressed textures kept there as .ktx2, made once) |
| `gfx/stream` | textures that don't all fit in memory, each a .ktx2 file: `stream.Textures *s = stream.open({.limit_mb = 512, .small = 128, .upload_mb = 4, .threads = 2}); defer s.close();` (zeros: these), `gpu.Texture t = s.add(path)` (its levels up to 128 x 128 read now and always there; `t.id` 0: `stream.why()`), then each frame, for what's drawn, `s.see(t, bounds, &cam, height, size)` (bounds in the world; size: how wide 0..1 of its uv is there) or `s.use(t, pixels)`, and one `s.next()` (never waits: what the threads read goes to the GPU, the next is asked for). `t` stays the same texture and gets sharper from the next draw on; what's not seen gives its memory back first; if what's seen is more than the limit, all of it is `s.blur` levels less sharp. `s.finish()` waits till it's all there; `s.drop(t)`; `s.used`, `s.wanted`, `s.loading` to look at. A model's: `model.of(&g, model.FULL, {.cache = "cache", .stream = s})`, `model.see(&m, s, place, &cam, height)` each frame (close s after `m.free()`) |
| `land` | the ground of a world as one file, any size: heights, a mix of up to 8 layers, holes; no GPU (below, `## land`) |
| `pieces` | a world in pieces around the camera, loaded and dropped within a limit; what's in one is the program's (below, `## pieces`) |
| `gfx/terrain` | a `std/land` ground drawn, however large: as fine near the camera as the file has it, coarser away from it, no cracks, no jumps, only what's around in memory (`limit_mb`: 32): `terrain.Terrain *t = terrain.open(m); defer t.close();` (NULL: `terrain.why()`; `{.limit_mb, .detail = 3, .threads}`), each frame `t.look(&cam)` once (never waits; `t.finish(&cam)` does, for a picture or a camera that jumped), then `terrain.draw_with(into, t, &cam, paint, args...)`: `paint(gfx.Corner c, args...)` as for a mesh (`c.uv`: x, z in the world). Ready: `terrain.lit` (args: suns, cam.pos, a light.Look, `t.map`, looks, layers), `terrain.shadowed_cascades` (then cs.map, cs.to_map, cs.spheres). `looks`: a `gpu.Texture` slice, a color and a normal texture a layer (or colors alone), `.repeat`, mipmapped; `layers`: a slice of `terrain.Layer {.size = 4, .roughness, .bumps, .upright}` (size: its texture's width on the ground; upright: rock on cliffs isn't stretched), up to 8; far away a texture is read larger, so its repeats don't show (`.pattern`: not so, paving). In a paint of one's own (std/gfx/pbr): `terrain.Blend b = terrain.blend(c, map, looks, layers)` (`.color`, `.normal`, `.roughness`; no pixel in a hole), or `terrain.cut(c, map)` for the holes alone. Shadows: `t.cast_all(&cs)` after `cs.fit`, `t.cast(into, &from)`. A 1080p frame of 450 000 triangles, 3 layers: 4 to 7 ms on a Vega 8. Grass: `terrain.Grass g = {.layer = 0, .thick = 40, .tall = 0.45f, .reach = 50, .low, .top, .wind = {0.4f, 0.1f}, .time = seconds}` (zeros: these, no wind), then `terrain.draw_grass(into, t, &cam, g, paint, args...)`, the paint a mesh's (`light.shade`, `light.shadowed_cascades`): on its layer only, none in holes or on cliffs, thinner away from the camera, with the ground as it's changed; made on the GPU at each draw (no memory; 2 ms) |
| `gfx/font` | text in a TrueType font: `font.Face face = font.face(tt, 18)` (a `truetype.Font` at 18 px; `face.atlas.id` 0: `font.why()`), `defer face.free();`, `face.write(screen, x, y, "Hello, שלום", color)` (UTF-8, `'\n'`: a line down, `face.line_height`; the letters' pictures made on the GPU as they come), `face.width(s)`, `face.height(s)`. Letters the font hasn't: from its fallbacks, `face.fallback(tt2)` (asked in order; emoji: `truetype.Font *emoji = truetype.emoji(); defer emoji.free(); if (emoji) face.fallback(emoji);`); a color letter drawn in its own colors. Left to right as written: right-to-left text isn't reordered yet; one code point a letter (an emoji's ZWJ sequences, flags, skin tones come as their parts) |
| `ui` | an immediate-mode GUI on std/gfx (an editor's panels, a game's menus): `ui.Ui u = ui.make(&face)` (a `gfx/font` Face: its size sets the rest), `defer u.free();`; each frame `u.begin(screen, ui.input(win))` (or a `ui.Input` you fill: tests, another input), then `if (u.panel("Inspector", x, y, w, h)) { ...; u.panel_end(); }` (moved by its title, resized by its corner, scrolled by the wheel, the one clicked in front, its contents cut at its edges), its widgets: `u.label(s)`, `u.button(s)` (true: clicked), `u.check(s, &on)`, `u.slider(s, &v, lo, hi)`, `u.slider_int`, `u.field(s, &buf)` (a `str.Buf`: typing, Backspace, Delete, arrows, Home, End; Shift with them or a mouse drag selects, Ctrl+A all; Ctrl+C / X the selection (none: all), Ctrl+V; typing replaces the selection), `u.text_area(s, &buf, lines)` (many lines: Enter, Up, Down; scrolled to its caret), `u.tree(s)` ... `u.tree_end()`, `u.separator()`, `u.space(h)`, `u.row(n)` (the next n side by side), `u.selectable(s, chosen)` (a list's row); pop-ups over all panels: `if (u.menu_bar()) { if (u.menu("File")) { if (u.item("Open", "Ctrl+O")) ...; if (u.menu("Recent")) { ...; u.menu_end(); } u.item("Grid", "", &grid); u.menu_end(); } u.menu_bar_end(); }` (before the panels: they stay under it; a menu opens on a click, the others by hovering while one's open; a press outside, Esc or a chosen item closes them), `u.combo("mode", &i, names)`, `u.context("name")` (a right-click on the last widget: a menu at the mouse, then `u.menu_end()`), `u.tooltip(s)` (the last widget's, after the mouse rests); docking: `u.dock_space()` (after the menu bar, before the panels: the rest of the target), then a panel dragged by its title shows where it would go: a place's middle (into its tabs) or a band along a side (the place split), elsewhere it stays floating; docked panels share a place as tabs (only the chosen one's `u.panel` is true; a tab dragged off floats it again), the bars between places resize them; `u.layout_save(&buf)`, `u.layout_load(s)` (the places as text: keep it in a file); drag and drop: `u.drag_source("asset", &id, "rock.png")` after the widget dragged (any type; its label follows the mouse; the widget isn't clicked), `if (u.drop_target("asset", &id))` after the one that takes it (only its kind, its type; outlined while one's over it); tabs in a panel: `if (u.tabs("name")) { if (u.tab("Mesh")) ...; if (u.tab("Material")) ...; u.tabs_end(); }`; then `u.end(win)` (drawn; copied text and the pointer's shape to the window). A widget is known by its label within its panel (`"Save##2"`: the part after `##` not shown). Its look, `u.style`: `ui.make` takes `ui.dark(face.line_height)`, `u.style = ui.light(face.line_height)` another; each color settable (`u.style.accent = ui.rgb(0x3a7bd5)`: the usual hex; Style's colors are 0xAABBGGRR), and `radius` (corners), `soft` (shadows), `pad`, `row`, `gap`, `border`, `shadow`; its own drawing in a widget: `u.box(x0, y0, x1, y1, color, radius, border, width)`, `u.box4` (each corner), `u.shadow(...)`, `u.gradient(x0, y0, x1, y1, from, to, down)` (a color running across), `u.text_at(x, y, s, color)`, `u.fill(...)`; in no panel these draw on the target, under all panels. For a game's menu: `u.keyboard = true` (Up and Down choose a widget, Left and Right move a slider, Enter clicks; the mouse, moved, chooses too; a gamepad: set `in.up`, `in.down`, `in.enter` of the `ui.Input`), `u.choose("Resume")` (in its panel: the one the keys start on), `if (u.area("menu", x, y, w, h)) { ...; u.panel_end(); }` (widgets with no title, frame or moving; `h` 0: down to the target's bottom), `u.push_face(&big)` ... `u.pop_face()` (another size of text, its widgets as tall), `u.fade = 0.5f` (what's added from here on, half seen; 1 again each frame), `u.want_cursor = window.CURSOR_NONE` just before `u.end(win)` (your own pointer drawn). `examples/ui.c-l` |
| `truetype` | fonts (stb_truetype, vendored). **For fonts the program ships, not ones from strangers: a font file made to break it can read and write out of bounds.** `truetype.Font *f = truetype.load(path)` (or `truetype.from(bytes)`; NULL: `truetype.why()`), `f.free()`; at a size in pixels (its em): `f.line(px)` (`ascent`, `descent`, `gap`), `f.glyph(cp, px)` (`advance`, `x0`, `y0`, `w`, `h`, `found`), `f.kern(a, b, px)`, `f.width(text, px)`, `f.render(cp, px, out, stride)` (its coverage, 0 .. 255), `f.has(cp)`, `truetype.next(s, &i)` (UTF-8's next code point). Color letters (emoji): `f.colored(cp)`, `f.render_color(cp, px, out, stride)` (0xAABBGGRR): COLR version 0's layers (Windows' Segoe UI Emoji) and CBDT's pictures (Noto Color Emoji; a font of only those opens too), not COLR version 1 or SVG; `truetype.emoji()`: the system's color emoji font (NULL: none, macOS's included) |
| `gltf` | glTF 2.0 files to plain data (no GPU): meshes, nodes, animations, skins, morphs, materials |
| `image` | `image.load(path, &w, &h)` (PNG, JPEG, BMP) → `uint32_t[..]` pixels 0xAABBGGRR; `image.save_bmp`; HDR (light past 1): `float px[..] = image.load_hdr(path, &w, &h)` (Radiance .hdr, RGBE, its run-length rows; 3 floats a pixel), `image.read_hdr(bytes, &w, &h)`, `image.save_hdr(path, px, w, h)` |
| `bc` | `bc.encode(px, w, h, bc.BC5, out[0..bc.bytes(bc.BC5, w, h)])`: BC1 color, BC4 one channel, BC5 two, BC7 color + alpha (best, slower) (std/gpu uses it: `gpu.BC7`, ...); `bc.decode`, `bc.half(px, w, h, out, srgb)`, `bc.mipmapped(px, w, h, format, srgb, at, &n)` (every level, encoded) |
| `ktx` | `ktx.Texture t = ktx.load("rock.ktx2"); defer t.free();` then `gpu.texture_levels(gpu.BC7_SRGB, t.w, t.h, t.level[0..t.levels])`; `ktx.save(path, format, w, h, levels)`; 2D, BCn and 8-bit formats, no supercompression |

```c
#include <stdio.h>
#import std/gpu

void add(size_t i, const float a[..], const float b[..], float out[..]) {
    out[i] = a[i] + b[i];
}

int main(void) {
    defer gpu.close();
    float a[4] = {1, 2, 3, 4}, b[4] = {10, 20, 30, 40}, out[4];
    if (!gpu.run(4, add, {gpu.INDEX, a, b, out})) {
        add(0, a, b, out);                   // no GPU: the same function on the CPU
        for (size_t i = 1; i < 4; i++) add(i, a, b, out);
    }
    printf("%g %g\n", out[0], out[3]);
    return 0;
}
```
```output
11 44
```

## audio

Sound out of the speakers: files played and mixed, looped, faded,
pitched and placed in 3D, plus sound your own code makes. Under it is
miniaudio 0.11.26, vendored unchanged (`std/audio/native/SOURCE.md`). The
system's sound layer is loaded when a device opens, so builds need no flags:
PulseAudio / PipeWire / ALSA on Linux, WASAPI on Windows, Core Audio on
macOS.

```c
#import std/audio
#import std/vec

int main(void) {
    audio.Device *dev = audio.open();                 // the speakers; NULL: audio.why()
    if (!dev) return 1;
    defer dev.close();                                // stops it, frees its sounds

    dev.play("click.wav");                            // once, then forgotten

    audio.Sound *music = dev.sound("theme.mp3", true);   // true: streamed; NULL: audio.why()
    if (music) {
        music.loop(true);
        music.volume(0.5f);
        music.start(2.0f);                            // fading in over 2 s
        // later: music.stop(1.0f) (fading out), music.playing(), music.seek(30),
        // music.time(), music.length()
    }

    audio.Sound *hum = dev.sound("engine.wav");       // read whole now (short sounds)
    if (hum) {
        hum.at((vec.vec3){4, 0, -2});                 // 3D from now on; s.flat(): not
        hum.range(1, 50);                             // full volume nearer than 1, quieter to 50
        hum.pitch(1.5f);                              // higher and faster (2: an octave)
        hum.start();
    }
    dev.listener((vec.vec3){0, 0, 0}, (vec.vec3){0, 0, -1});   // the ears: place, looking along; +y up
    dev.master(0.8f);                                 // all of it
    dev.pause(true);                                  // silence (false: on again)
    return 0;
}
```

A `Sound` is stopped until `s.start()`. `s.free()` frees it; the ones still
there are freed by `dev.close()`. `dev.play`'s sounds are flat, can't be
changed, and free themselves at their end. A file `dev.play` can't read
is silence, because it's read on another thread.

**Your own samples.** `fill` is called on the system's audio thread for
the next frames. They are interleaved floats, -1 .. 1, `dev.channels` a
frame, and already hold the sounds' mix: add yours, or write over it.

```c
#import std/audio
#import std/atomic
#import std/thread
#include <math.h>

struct Synth { float phase; uint32_t hz; };           // hz: set by main (atomic)

void fill(audio.Device *dev, float out[..]) {
    Synth *s = dev.user;
    float step = 6.2831853f * (float)atomic.load(&s.hz) / dev.rate;
    for (size_t i = 0; i < out.len; i += dev.channels) {
        float v = 0.2f * sinf(s.phase);
        for (uint32_t c = 0; c < dev.channels; c++) out[i + c] += v;
        s.phase = fmodf(s.phase + step, 6.2831853f);
    }
}

int main(void) {
    Synth synth = {0, 440};
    audio.Device *dev = audio.open(fill, &synth);     // (fill, user, rate = 0, channels = 0)
    if (!dev) return 1;
    defer dev.close();
    thread.sleep(0.2);
    atomic.store(&synth.hz, 660);                     // from main: atomic
    thread.sleep(0.2);
    return 0;
}
```

`fill` runs while your code goes on. It must be quick and never wait: no
`mem.alloc`, locks, files or `printf`, because each can stall it and you'd
hear a click or a gap. Share data with it through std/atomic. Rate and
channels 0 take the device's own; others are converted.

**Files as floats.**

```c
#import std/audio
#import std/mem

int main(void) {
    audio.Clip c = audio.load("boom.wav");            // WAV, FLAC, MP3 (by their bytes)
    defer mem.free(c.pcm.ptr);                        // c.pcm.ptr NULL: audio.why()
    // c.pcm: frames * channels floats, interleaved; c.rate, c.channels, c.frames()
    audio.Clip m = audio.load("song.mp3", 48000, 1);  // converted to 48 kHz mono
    defer mem.free(m.pcm.ptr);
    // audio.read(bytes): the same from a file's bytes

    audio.Device *dev = audio.mixer(48000, 2);        // (no speakers: below)
    defer dev.close();
    if (c.pcm.ptr) {
        audio.Sound *s = dev.clip_sound(&c);          // a Clip as a Sound (reads c: free s first)
        s.start();
        float out[2 * 1024];
        dev.mix(out);                                 // the next 1024 frames
        s.free();
    }
    return 0;
}
```

**No speakers.** `audio.mixer(rate, channels)` gives a Device whose frames
you ask for with `dev.mix(out)`: the sounds and fill, as the speakers would
get them. Use it for tests, for writing sound to a file, or inside another
audio system. A sound at volume 1 and pitch 1 comes out bit for bit as it
went in. `audio.silent_devices(true)` makes later `open`s use a silent
device: time goes on and `fill` is called, but nothing is heard. With no
sound card at all, `open` does that by itself, and `dev.backend()` is
`"Null"`.

One thread uses a device and its sounds: your main loop, not `fill`.
