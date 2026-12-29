# The GPU

With `std/gpu` an ordinary C-Like function runs on the GPU: for each item of
an array, for each corner of a triangle, or for each pixel. There is no
second language to write and nothing to set up. `std/gfx` builds on it:
meshes, cameras, lights, models.

Such a program needs Vulkan to run (it comes with the graphics driver), and
nothing extra to build.

- [Run a function on the GPU](#run-a-function-on-the-gpu)
- [What GPU code can do](#what-gpu-code-can-do)
- [Pictures and volumes: 2D and 3D runs](#pictures-and-volumes-2d-and-3d-runs)
- [Keep data on the GPU](#keep-data-on-the-gpu)
- [Several runs together](#several-runs-together)
- [Add up an array](#add-up-an-array)
- [Groups](#groups)
- [Draw a triangle](#draw-a-triangle)
- [Settings of a draw](#settings-of-a-draw)
- [Textures](#textures)
- [Draw into a texture](#draw-into-a-texture)
- [Draw in a window](#draw-in-a-window)
- [Let the GPU decide what to draw](#let-the-gpu-decide-what-to-draw)
- [Read pixels back, measure time](#read-pixels-back-measure-time)
- [3D with std/gfx](#3d-with-stdgfx)
- [Example programs](#example-programs)

## Run a function on the GPU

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
        printf("%g %g %g %g\n", out[0], out[1], out[2], out[3]);
    } else {
        printf("no GPU: %s\n", gpu.why());
    }
    return 0;
}
```

`gpu.run(4, add, { ... })` calls `add` four times, all at once on the GPU.
The `{ }` holds `add`'s arguments, checked like those of a normal call.
`gpu.INDEX` stands for the number of the item: 0, 1, 2, 3.

`add` is still a normal function: `add(2, a, b, out)` runs it on the CPU.

How the arguments travel:

- **`const` slices** are copied to the GPU.
- **Other slices** are copied there, and back when the run is done.
- **Values** (numbers, vectors, matrices, structs) go to every item; up to
  64 KB together.

If it can't run, `gpu.run` returns false and `gpu.why()` says why.

`gpu.device()` is the GPU's name. The environment variable `CLC_GPU=name`
picks another one.

## What GPU code can do

clc checks the function, and all the functions it calls, while it builds.

| works | doesn't |
|---|---|
| arithmetic, `if`, loops, structs, local arrays | pointers and the heap |
| slices, also parts of them: `a[lo..hi]` | the C library (`printf`, `malloc`, ...) |
| `std/math`, `std/vec`, `std/atomic` | strings |
| your own functions, generic ones too | recursion, function pointers, nested functions |
| `^^`, `<<<`, `defer` | `goto`, globals that change |

In GPU code a `{ }` names its type: `(vec.vec3){1, 0, 0}`.

An `#if` in GPU code works as in C. clc itself has to work it out, so one with
a macro that takes arguments is an error.

`double` and `int64_t` work where the GPU has them.

`clc -print-spirv file.c-l` shows the code the GPU gets (SPIR-V, what Vulkan
takes).

## Pictures and volumes: 2D and 3D runs

Give two sizes and use `gpu.X` and `gpu.Y`; a third size adds `gpu.Z`.

```c
#import std/gpu

void darker(size_t x, size_t y, float img[..], size_t w) {
    img[y * w + x] *= 0.5f;
}

bool darken(float img[..], size_t w, size_t h) {
    return gpu.run({w, h}, darker, {gpu.X, gpu.Y, img, w});
}
```

## Keep data on the GPU

Copying takes time. When many runs use the same array, keep it there:

```c
#import std/gpu

void step(size_t i, float pos[..], const float vel[..]) {
    pos[i] += vel[i] * 0.01f;
}

bool simulate(float pos[..], const float vel[..]) {
    if (!gpu.store(pos) || !gpu.store(vel)) return false;  // copied to the GPU, kept there
    defer {
        gpu.drop(pos);                                     // the GPU's copies freed
        gpu.drop(vel);
    }
    for (int k = 0; k < 1000; k++) {
        if (!gpu.run(pos.len, step, {gpu.INDEX, pos, vel})) return false;   // no copying
    }
    return gpu.load(pos);                                  // copied back now
}
```

## Several runs together

A batch records runs and starts them with one call. Your program goes on
while the GPU works.

```c
#import std/gpu

void twice(size_t i, const float in[..], float out[..]) { out[i] = in[i] * 2; }
void plus1(size_t i, const float in[..], float out[..]) { out[i] = in[i] + 1; }

bool both(const float in[..], float tmp[..], float out[..]) {
    gpu.Batch b = {};
    defer b.free();
    b.add(in.len, twice, {gpu.INDEX, in, tmp});
    b.add(in.len, plus1, {gpu.INDEX, tmp, out});     // tmp stays on the GPU between them
    if (!b.submit()) return false;                   // starts them, returns at once
    // ... other work ...
    return b.wait();                                 // waits, then copies the results back
}
```

- `b.submit()` again repeats the same runs with the arrays as they are now.
- `b.reset()` empties the batch for new runs.
- `b.draw(...)` records a [draw](#draw-a-triangle).

## Add up an array

```c
#import std/gpu

float larger(float a, float b) { return a > b ? a : b; }

bool totals(const float a[..]) {
    float sum, lowest, highest, same;
    return gpu.sum(a, &sum) && gpu.min(a, &lowest) && gpu.max(a, &highest) &&
           gpu.reduce(a, larger, &same);             // with a function of your own
}
```

`gpu.reduce` combines the items in any order, so your function must give the
same answer for any order. An empty array has a sum of 0, and no `min` or
`max`: they return false.

## Groups

The GPU runs items in groups of 64. The items of a group can share a small,
fast memory and wait for each other. This is for speed; most programs don't
need it.

```c
#import std/gpu

// the sum of each group's items
void group_sum(size_t i, size_t local, const float v[..], float sums[..], float shared[..]) {
    shared[local] = v[i];
    gpu.wait_group();                                // until every item of the group is here
    for (size_t half = shared.len / 2; half > 0; half /= 2) {
        if (local < half) shared[local] += shared[local + half];
        gpu.wait_group();
    }
    if (local == 0) sums[i / shared.len] = shared[0];
}

bool sums_of(const float v[..], float sums[..]) {
    return gpu.run(v.len, group_sum, {gpu.INDEX, gpu.LOCAL, v, sums, gpu.GROUP_MEM}, 128);
}
```

- `gpu.LOCAL` is the item's number in its group.
- `gpu.GROUP_MEM` is the memory the group shares.
- `128` is the size of a group (left out: 64). The number of items must be a
  multiple of it when the function waits.
- On the CPU, call it with `gpu.ALONE` last, as a group of one:
  `group_sum(i, 0, v, sums, one, gpu.ALONE)`, where `one` has one item.

## Draw a triangle

A draw uses two functions. The first is called for each **corner** and says
where it goes. The second is called for each **pixel** inside and gives its
color.

```c
#include <stdio.h>
#import std/gpu
#import std/vec

struct Point {
    gpu.Place at;                    // where: x and y from -1 to 1, y up
    vec.vec3 color;                  // anything else you want in the pixels
};

Point corner(size_t i, const vec.vec2 pos[..], const vec.vec3 colors[..]) {
    return (Point){(gpu.Place){pos[i].x, pos[i].y, 0, 1}, colors[i]};
}

vec.vec4 paint(Point p) {            // p: blended between the three corners
    return (vec.vec4){p.color.x, p.color.y, p.color.z, 1};
}

int main(void) {
    defer gpu.close();
    enum { W = 400, H = 300 };
    static uint32_t img[W * H];      // the picture: 0xAABBGGRR, its top row first

    vec.vec2 pos[3] = {{-0.8f, -0.8f}, {0.8f, -0.8f}, {0, 0.8f}};
    vec.vec3 colors[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};

    if (!gpu.draw({W, H}, img, 3, corner, {gpu.INDEX, pos, colors}, paint, {gpu.CORNER}))
        printf("no GPU: %s\n", gpu.why());
    return 0;
}
```

- `3` is the number of corners; each three make a triangle.
- `gpu.CORNER` stands for what `corner` returned, blended for this pixel.
- `paint` can also take `gpu.X` and `gpu.Y`, the pixel's column and row.
- `gpu.discard()` in `paint` leaves the pixel as it was (leaves, fences).
- `gpu.ddx(v)` and `gpu.ddy(v)` in `paint`: how much `v` changes to the next
  pixel.
- Both functions can be generic. Their slices must be `const`.

A draw costs the CPU about 2 microseconds.

`examples/triangle.c-l` saves this picture as a file.

## Settings of a draw

They go last, in a `gpu.Draw`. Leave out what you don't need:

```c
#import std/gpu
gpu.Draw how = {.clear = 0xff000000, .depth = true, .cull = gpu.CULL_BACK};
```

**What was there before**

| setting | what it does |
|---|---|
| `.clear` | the color the picture starts with (default: see-through black) |
| `.keep` | draw over what's there; nothing is cleared |

**What hides what**

| setting | what it does |
|---|---|
| `.depth` | near things hide far ones |
| `.depth_test` | (turns `.depth` on) which pixel wins: `gpu.LESS` (default), `LESS_EQUAL`, `EQUAL`, `GREATER`, `GREATER_EQUAL`, `ALWAYS` |
| `.see_through` | with `.depth`: hidden by nearer things, but hides nothing itself (glass) |
| `.cull` | skip triangles seen from behind (`gpu.CULL_BACK`) or from the front (`CULL_FRONT`); the front has its corners counterclockwise |

`EQUAL`, with `.see_through`, is for drawing the same thing a second time: only
its visible pixels are painted. `GREATER` and
`GREATER_EQUAL` are for a reversed depth, more precise far away: the depth is
then cleared to 0.

**What is drawn, and where**

| setting | what it does |
|---|---|
| `.blend` | `gpu.BLEND_ALPHA`: mixed with what's there by its alpha; `BLEND_ADD`: added to it |
| `.shape` | `gpu.TRIANGLES` (default), `LINES`, `POINTS` |
| `.index` | a list of corner numbers, so that triangles can share corners; `gpu.INDEX` is then `index[k]` |
| `.instances` | draw it this many times; `gpu.INSTANCE` in the corner function's `{ }` says which copy |
| `.area` | squeeze the draw into this part of the picture: `{x, y, w, h}` (`.clear` still clears all of it) |
| `.clip` | cut away everything outside this part; nothing moves |

**For shadow maps**

| setting | what it does |
|---|---|
| `.depth_bias`, `.slope_bias` | push the depth back a little, so that things don't shadow themselves |
| `.depth_clamp` | things behind the light's near side still cast a shadow |

## Textures

A texture is a picture on the GPU:

```c
#import std/gpu
#import std/vec

struct Point {
    gpu.Place at;
    vec.vec2 uv;                     // the place in the picture: 0 .. 1 each way
};

vec.vec4 paint(Point p, gpu.Texture photo) {
    return gpu.sample(photo, p.uv);
}

gpu.Texture upload(const uint32_t px[..], int w, int h) {
    gpu.Texture t = gpu.mipmap(gpu.texture(px, w, h));   // (t.id is 0 if it failed)
    t.repeat = true;                                     // past its edge it starts again
    return t;
}
```

Give it to the pixel function: `paint, {gpu.CORNER, photo}`. Free it with
`gpu.drop_texture(t)`.

- `gpu.mipmap` adds smaller copies, so it doesn't shimmer far away.
- `t.aniso`: sharpness at flat angles, up to 16 (after `gpu.mipmap`: 4; 0:
  the fastest).
- `t.nearest = true` shows square pixels instead of smooth ones.
- `gpu.sample` works on the CPU too (the first time it reads the pixels back).
- Textures can be made, changed and dropped between draws, without waiting.
  `gpu.update(t, px, x, y, w, h)` gives a part of one new pixels.
- `gpu.texture_floats(px, w, h, channels)` takes float pixels, brighter than
  white too.
- `gpu.bytes_of(t)` is its memory on the GPU, `gpu.format_of(t)` its format.
  `gpu.bytes_for(format, w, h, levels)`: before you make it.
- A function can take many textures as a slice, `const gpu.Texture all[..]`
  (up to 256), and choose one for each pixel: `gpu.sample(all[c.material], uv)`.
  A number past the end takes the last. One such slice a draw or run; hand it
  whole to the functions it calls. `all.len` and `all[i].w` work.

**Other ways to read one**

| call | what for |
|---|---|
| `gpu.sample_level(t, uv, 2.5f)` | a certain mip level (here between 2 and 3) |
| `gpu.sample_grad(t, uv, dx, dy)` | inside an `if`: you say how fast `uv` changes |

**Formats**: the last argument, `gpu.texture(px, w, h, gpu.SRGB)`.

| format | for |
|---|---|
| (none) | the values as they are |
| `gpu.SRGB` | colors from a picture file, when you compute light |
| `gpu.R8`, `gpu.RG8` | only red, or red and green: less memory |
| `gpu.BC1`, `BC7` | compressed colors; `BC1_SRGB`, `BC7_SRGB` for picture files |
| `gpu.BC4`, `BC5` | compressed, one or two values (roughness, normal maps) |

A `.ktx2` file holds compressed levels that are ready to use (`std/ktx`):
`gpu.texture_levels(gpu.BC7_SRGB, t.w, t.h, t.level[0..t.levels])`.
`gpu.add_levels` and `gpu.drop_levels` make a texture sharper or smaller while
it's in use; `std/gfx/stream` does that for you.

## Draw into a texture

A target is a texture you can draw into and read later: for shadows, mirrors
and effects. It goes where the picture went.

```c
#import std/gpu
#import std/vec

struct Point { gpu.Place at; vec.vec2 uv; };

Point whole(size_t i) {                      // two triangles over the whole picture
    float x = i == 1 || i == 2 || i == 4 ? 1 : -1, y = i == 2 || i == 4 || i == 5 ? 1 : -1;
    return (Point){(gpu.Place){x, y, 0, 1}, (vec.vec2){(x + 1) / 2, (1 - y) / 2}};
}

vec.vec4 rings(Point p) {
    float d = vec.length(p.uv - (vec.vec2){0.5f, 0.5f}) * 20;
    float v = d - (float)(int)d;
    return (vec.vec4){v, v, v, 1};
}

vec.vec4 copy(Point p, gpu.Texture from) { return gpu.sample(from, p.uv); }

bool two_steps(uint32_t img[..], size_t w, size_t h) {
    gpu.Texture t = gpu.target(256, 256, gpu.HALF);
    if (!t.id) return false;
    defer gpu.drop_texture(t);
    return gpu.draw(t, 6, whole, {gpu.INDEX}, rings, {gpu.CORNER}) &&
           gpu.draw({w, h}, img, 6, whole, {gpu.INDEX}, copy, {gpu.CORNER, t});
}
```

**Formats**

| format | for |
|---|---|
| `gpu.RGBA`, `gpu.SRGB` | ordinary colors |
| `gpu.HALF` | light brighter than white (HDR) |
| `gpu.R11G11B10F` | the same in half the memory, no alpha |
| `gpu.RG16F`, `gpu.R16F`, `gpu.FLOAT` | two numbers, one, one precise one |
| `gpu.DEPTH` | only the depth: a shadow map |

**More**

- **Smooth edges**: `gpu.target(w, h, gpu.HALF, 4)` takes 4 samples a pixel.
- **Shadows**: a pixel function with a `gpu.Shadow map` parameter calls
  `gpu.shadow(map, uv, z)`: 1 in the light (and past the map's edges), 0 in the
  shadow, soft between them. `gpu.sample(map, uv).x` is the depth itself.
- **Mip levels**: `gpu.target_levels(w, h, gpu.HALF, 0)` (0: all of them). Draw
  into one with `t.level(k)`, reading another. A draw can't read the part it
  draws into.
- **All around you**: `gpu.cube(256, gpu.HALF, 0)` has six faces, `c.face(f)` in
  the order +x, -x, +y, -y, +z, -z. Read it along a direction with a
  `gpu.Cube c` parameter: `gpu.sample_dir(c, dir)`, or a certain level with
  `gpu.sample_dir_level(c, dir, 2)`. (Which way each face lies:
  [below](#a-cubes-faces).)
- **Several at once**: `gpu.draw(gpu.targets(a, b, c), ...)`. The pixel function
  returns a struct with a field for each. 2 to 4 targets of one size, without
  levels, faces or extra samples, and not `DEPTH`.
- **Without triangles**: `gpu.run(t, f, {gpu.X, gpu.Y, ...})` sets each pixel of
  the target to what `f` returns (a `vec.vec4`, or a float for red). Its slices
  are only read. Not into `SRGB`, `DEPTH` or smooth-edge targets.
- **Decided while it runs**: `gpu.draw(canvas, ...)` with a `gpu.Canvas`:
  `{.win}`, `{.tex}`, or `{.px, .w, .h}`.

Draws into targets are sent together and not waited for.

### A cube's faces

For face `f`, `u` goes right and `v` down, seen from inside:

| face | 0: +x | 1: -x | 2: +y | 3: -y | 4: +z | 5: -z |
|---|---|---|---|---|---|---|
| `u` goes to | -z | +z | +x | +x | +x | -x |
| `v` goes to | -y | -y | +z | -z | -y | -y |

## Draw in a window

```c
#include <stdio.h>
#import std/gpu
#import std/vec
#import std/window

struct Point { gpu.Place at; vec.vec3 color; };

Point corner(size_t i, float move) {
    vec.vec2 pos[3] = {{-0.5f, -0.5f}, {0.5f, -0.5f}, {0, 0.5f}};
    vec.vec3 colors[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    return (Point){(gpu.Place){pos[i].x + move, pos[i].y, 0, 1}, colors[i]};
}

vec.vec4 paint(Point p) { return (vec.vec4){p.color.x, p.color.y, p.color.z, 1}; }

int play(void) {
    defer gpu.close();
    window.Window *win = window.open("a triangle", 800, 600);
    if (!win) {
        printf("no window: %s\n", window.why());
        return 1;
    }
    defer win.close();

    float move = 0;
    while (win.next()) {                              // false once it's closed
        if (win.key(window.KEY_LEFT)) move -= 0.01f;  // held down
        if (win.key(window.KEY_RIGHT)) move += 0.01f;
        if (win.pressed(' ')) move = 0;               // just pressed
        gpu.draw(win, 3, corner, {gpu.INDEX, move}, paint, {gpu.CORNER},
                 (gpu.Draw){.clear = 0xff202020});
        win.show();                                   // on the screen
    }
    return 0;
}
```

The mouse, typed text, the clipboard and dropped files:
[std.md](std.md#window).

`gpu.present(win, gpu.MAILBOX)` sets the pace of the frames:

| pace | what it means |
|---|---|
| `gpu.VSYNC` | with the screen (default) |
| `gpu.VSYNC_RELAXED` | the same, but a late frame is shown at once |
| `gpu.MAILBOX` | as fast as it can; the screen shows the newest, no tearing |
| `gpu.IMMEDIATE` | as fast as it can; may tear |

Frames drawn quickly wait in line for the screen, so each is seen two or three
refreshes after it was made. `gpu.latency(win, 1)` lets only one wait: `win.show()`
then returns late enough that the keys and the mouse it's drawn from are fresh.
A frame that takes too long is seen as a skip sooner. False (`gpu.why()`) where
the GPU can't do it; `gpu.latency(win, 0)`: as before.

## Let the GPU decide what to draw

With thousands of objects, a run can work out which ones are visible and
write the draws itself, without the CPU reading anything back:

1. `gpu.store(args)`, a slice of `gpu.DrawArgs {count, instances, first,
   first_instance}`, one for each object.
2. A `gpu.run` fills it. `instances` 0: the object isn't drawn.
3. `gpu.draw(t, 0, corner, {...}, paint, {...}, (gpu.Draw){.indirect = args})`
   draws them all.

- `gpu.INSTANCE` counts from `first_instance`: use it to know which object it
  is.
- `.indirect_count = counts` (a stored slice): its first item says how many of
  them are used, where the GPU can do that.
- With `.index`, use `.indirect_indexed` and `gpu.DrawIndexedArgs`. Its `offset`
  is added to each index.

## Read pixels back, measure time

None of these make the frame wait.

**A part of a target**

```c
#import std/gpu

uint32_t ask(gpu.Texture t) { return gpu.read(t, 0, 0, 16, 16); }     // a ticket

bool answered(uint32_t ticket, uint32_t px[..]) {    // px: 16 * 16; ask each frame
    return gpu.read_done(ticket, px);                // true: px is filled
}
```

That works for targets with 4 bytes a pixel, and up to 8 can be on their way.
`gpu.read_done(ticket, px, true)` waits.

**The window's frames** (a video): call `gpu.grab(win)` before `win.show()`.
A frame or two later `gpu.grabbed(win, px)` gives the oldest one that's ready,
or 0 if there is none yet (else the frame's number). `gpu.grabbed(win, px, true)` waits for it.

**Time**: `gpu.mark(win, "shadows")` names the draws after it. Two frames
later `gpu.times(win, t)` fills `gpu.Time t[8]` with each name and its time on
the GPU: `t[i].name`, `t[i].ms`. Up to 32 sections a frame; the name `""` ends one.

## 3D with std/gfx

`std/gfx` has what most 3D programs need, so that you don't write corner
functions yourself.

```c
#import std/gfx
#import std/gfx/light
#import std/vec
#import std/window

void turning_cube(void) {
    defer gfx.close();
    window.Window *win = window.open("a cube", 800, 600);
    if (!win) return;
    defer win.close();

    gfx.Target screen = gfx.window(win);
    gfx.Mesh cube = gfx.cube();
    defer cube.free();
    gfx.Camera cam = {.pos = {0, 1, 4}};                  // looks at 0, 0, 0
    light.Sun suns[1] = {{.dir = {-0.5f, -1, -0.6f}}};
    light.Look red = {.color = {0.9f, 0.2f, 0.2f, 1}, .shine = 32};

    gfx.Transform place = {};
    for (float a = 0; win.next(); a += 0.01f) {
        place.turn = vec.quat_axis((vec.vec3){0, 1, 0}, a);
        gfx.clear(screen, 0xff202020);
        gfx.draw_mesh_with(screen, &cube, &cam, place, light.shade, suns, cam.pos, red);
        win.show();
    }
}
```

`light.shade` is the pixel function, and what comes after it are its
arguments. Write your own the same way: it takes a `gfx.Corner c` first
(`c.world`, `c.normal`, `c.uv`, `c.uv2`, `c.color`).

**[gfx.md](gfx.md)** goes on from here: shadows, realistic light, 3D models,
text, picking with the mouse, effects, large worlds.

## Example programs

Build them all with `make examples`.

| program | what it shows |
|---|---|
| `examples/nbody.c-l` | computing: thousands of stars pulling each other |
| `examples/triangle.c-l` | the smallest draw |
| `examples/texture.c-l` | a picture on a square |
| `examples/cube.c-l` | a lit cube, saved as a picture |
| `examples/window.c-l` | the cube in a window, with its shadow |
| `examples/model.c-l` | a glTF model: `./model x.glb` |
| `examples/pbr.c-l` | the same with realistic light: `./pbr x.glb` |
| `examples/curtain.c-l` | cloth |
| `examples/terrain.c-l` | a land to walk on |
