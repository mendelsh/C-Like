# 3D: std/gfx

Meshes, cameras, light, shadows, models and large worlds, built on
[std/gpu](gpu.md). Read [the guide's 3D part](gpu.md#3d-with-stdgfx) first: it
has the smallest complete program. This page is what comes after it.

- [Meshes and draws](#meshes-and-draws)
- [Text](#text)
- [What's under the mouse](#whats-under-the-mouse)
- [Draw only what's visible](#draw-only-whats-visible)
- [Far away, mirrors, parts of a picture](#far-away-mirrors-parts-of-a-picture)
- [gfx/light: simple light and shadows](#gfxlight-simple-light-and-shadows)
- [gfx/pbr: realistic light](#gfxpbr-realistic-light)
- [gfx/post: effects on the whole picture](#gfxpost-effects-on-the-whole-picture)
- [gltf and gfx/model: 3D models](#gltf-and-gfxmodel-3d-models)
- [gfx/stream: more textures than fit in memory](#gfxstream-more-textures-than-fit-in-memory)
- [gfx/terrain: a land drawn](#gfxterrain-a-land-drawn)

Every draw is false when it fails, and `gfx.why()` says why.

## Meshes and draws

A mesh is `gfx.cube()`, `gfx.sphere(n)`, `gfx.plane()`, or your own arrays:
`gfx.Mesh m = {.pos = p, .normal = n, .uv = uv, .index = ix}`. Only `pos` is
needed. `m.store()` keeps it on the GPU until `m.free()`.

You can draw into three kinds of place, all a `gfx.Target`:

| call | draws into |
|---|---|
| `gfx.window(win)` | a window |
| `gfx.picture(w, h, px)` | pixels in memory |
| `gfx.texture(t)` | a `gpu.target` |

| draw | what it does |
|---|---|
| `gfx.clear(t, 0xff202020)` | starts the picture |
| `gfx.draw_mesh(t, &m, &cam, place, color)` | one color, no light |
| `gfx.draw_mesh_with(t, &m, &cam, place, paint, ...)` | with your pixel function and its arguments |
| `gfx.draw_instanced_with(t, &m, &cam, place, places, paint, ...)` | many copies in one draw, a `vec.mat4` for each |
| `gfx.draw_skinned_with(t, &m, &skin, &cam, place, paint, ...)` | bent by a skeleton: `gfx.Skin {.joints, .weights, .matrices}` |
| `gfx.draw_morphed_with(t, &m, &morph, skin_or_NULL, &cam, place, paint, ...)` | changing shape: `gfx.Morph {.pos, .normal, .weights}` |

A place is a `gfx.Transform {.pos, .turn, .scale}`. Its turn is a rotation
(`vec.quat`), or angles with `[gfx.Angles]gfx.Transform`, or
`[vec.mat4]gfx.Transform` takes any matrix.

Your pixel function gets a `gfx.Corner c` first: `c.world` (its place), `c.normal`,
`c.uv`, `c.uv2`, `c.color`. `gfx.uv_at(c, r)` reads the uv set and transform
that a `gfx.UV` names.

Of two surfaces at exactly the same place, the one drawn later is seen.

For see-through things draw into `gfx.blended(t)`, after the solid ones, the
farthest first. For your own `gpu.draw` into any target, use `gfx.canvas(t)`.

**Trees in the wind**: a function of yours moves the corners of every copy.

```c
#import std/gfx
#import std/gfx/light
#import std/math
#import std/vec

struct Wind { vec.vec3 push; float time; };

// where this corner is in the world (local: its place in the mesh)
vec.vec3 sway(gfx.Corner c, vec.vec3 local, uint32_t copy, Wind w) {
    return c.world + w.push * (local.y * math.sin(w.time + (float)copy));
}

bool draw_trees(gfx.Target t, const gfx.Mesh *tree, const gfx.Camera *cam, const vec.mat4 places[..],
                const light.Sun suns[..], light.Look look, float time) {
    Wind wind = {.push = {0.1f, 0, 0}, .time = time};
    gfx.Transform all = {};
    return gfx.draw_instanced_moved(t, tree, cam, all, places, Wind, sway, wind,
                                    light.shade, suns, cam.pos, look);
}
```

## Text

`gfx.text(screen, 10, 10, "60 fps")` writes with a small built-in font (ASCII),
in any color and whole size. `gfx.text_width(s)` and `gfx.text_height(s)` are
its size.

For any other font or language, use `std/gfx/font`:

```c
#import std/gfx
#import std/gfx/font
#import std/truetype
#import std/window

void hello(window.Window *win, truetype.Font *tt) {     // tt: truetype.load("my.ttf")
    font.Face face = font.face(tt, 18);                 // 18 pixels
    defer face.free();
    truetype.Font *emoji = truetype.emoji();            // the system's; NULL if there is none
    defer emoji.free();
    if (emoji) face.fallback(emoji);                    // for letters tt doesn't have

    gfx.Target screen = gfx.window(win);
    while (win.next()) {
        gfx.clear(screen, 0xff202020);
        face.write(screen, 20, 20, "Hello, привет 🙂", {1, 1, 1, 1});
        win.show();
    }
}
```

- `face.width(s)`, `face.height(s)`: the size of a text. `face.line_height`:
  one line. `'\n'` starts a new line.
- `face.atlas.id` is 0 if it couldn't be made: `font.why()`.
- Several fallbacks are asked in order. Emoji come in their own colors.
- Not yet: right-to-left text isn't reordered, and an emoji made of several
  (a flag, a skin tone, a family) is drawn as its parts.

## What's under the mouse

Draw the scene a second time, with a number for each thing, and ask for the
number under the mouse. It never waits; the answer comes a frame or so later.

```c
#import std/gfx

// once: gfx.Picker p = gfx.picker(w, h); defer p.drop();
void ask(gfx.Picker *p, const gfx.Mesh meshes[..], const gfx.Transform places[..],
         const gfx.Camera *cam, int x, int y) {
    gfx.pick_begin(p);
    for (size_t i = 0; i < meshes.len; i++) {
        gfx.draw_id(p, &meshes[i], cam, places[i], (uint32_t)i + 1);     // numbers from 1
    }
    gfx.pick(p, x, y);
}

bool answer(gfx.Picker *p, uint32_t *id) {     // each frame; true: *id is there (0: nothing)
    return gfx.picked(p, id);
}
```

- Numbers go up to 2^24 - 1. The nearest thing wins.
- `gfx.picked(p, id, true)` waits.
- In your own draw, the pixel function returns `gfx.id_color(id)`.

## Draw only what's visible

```c
#import std/gfx

bool in_view(const gfx.Camera *cam, gfx.Target t, const gfx.Mesh *m, gfx.Transform place) {
    gfx.Bounds around = m.bounds();                        // work it out once and keep it
    gfx.Frustum view = cam.frustum(gfx.aspect(t));
    return gfx.visible(&view, around.moved(gfx.matrix(&place)));
}
```

| call | |
|---|---|
| `m.bounds()`, `gfx.bounds_of(points)` | a box (`lo`, `hi`) and a sphere (`center`, `radius`) |
| `cam.frustum(aspect)`, `gfx.frustum_of(matrix)` | what a camera sees, or a light |
| `gfx.cull(&f, bounds, keep)` | many at once: `keep` gets the numbers of the visible ones |
| `gfx.cull_spheres(&f, spheres, keep)` | the same for `vec4` spheres: the fastest, about 6 ns each |
| `gfx.sees_sphere(f, center, r)`, `gfx.sees_box(f, lo, hi)` | also in GPU code, for [indirect draws](gpu.md#let-the-gpu-decide-what-to-draw) |

## Far away, mirrors, parts of a picture

- **Things flicker far away?** Set `t.reverse_z = true` on the target: the depth
  is then precise far away too. With `cam.far = 1e30f` there is no far end.
- **A mirror or water**: `cam.clip = {nx, ny, nz, d}` cuts away everything under a
  plane (where `n . p + d < 0`). Use it for the mirrored camera, so that it
  doesn't see what's under the water.
- **A part of the picture, shadow settings**: a target's `.area`,
  `.depth_bias`, `.slope_bias` and `.cull` go for all its draws. They mean the
  same as [in a draw](gpu.md#settings-of-a-draw).

## gfx/light: simple light and shadows

`light.shade` lights a mesh; `light.textured` does it with a texture. A
`light.Sun` has a direction and a color. A `light.Look` is the surface: `.color`,
`.shine`, `.ambient`, `.cutoff` (pixels with less alpha are holes: leaves).

**One shadow map** is enough for a small scene. Each frame: aim it, draw what
casts a shadow into it, then draw the scene with `light.shadowed`.

```c
#import std/gfx
#import std/gfx/light

// once: light.Shadow sh = light.shadow(2048); defer sh.free();
void draw_scene(gfx.Target screen, light.Shadow *sh, const gfx.Mesh *ball, gfx.Transform at,
                const gfx.Camera *cam, const light.Sun suns[..], light.Look red) {
    light.aim(sh, suns[0], {0, 0, 0}, 4);                // the area: around 0, radius 4
    light.cast(sh, ball, at);
    gfx.clear(screen, 0xff202020);
    gfx.draw_mesh_with(screen, ball, cam, at, light.shadowed, suns, cam.pos, red,
                       sh.map, sh.to_map);
}
```

With a texture: `light.textured_shadowed`.

**A large world** needs cascades: several maps that follow the camera, sharp
near it and reaching far.

```c
#import std/gfx
#import std/gfx/light

// once: light.Cascades cs = light.cascades(2048, 3); defer cs.drop();
void draw_world(gfx.Target screen, light.Cascades *cs, const gfx.Mesh *house, gfx.Transform at,
                const gfx.Camera *cam, const light.Sun suns[..], light.Look look) {
    cs.fit(cam, gfx.aspect(screen), suns[0], 60);        // shadows up to 60 away
    cs.cast_all(house, at);
    gfx.clear(screen, 0xffe8c8a0);
    gfx.draw_mesh_with(screen, house, cam, at, light.shadowed_cascades, suns, cam.pos, look,
                       cs.map, cs.to_map, cs.spheres);
}
```

What can cast a shadow into cascades:

| call | casts |
|---|---|
| `cs.cast_all(&m, place)` | a mesh |
| `cs.cast_all_instanced(&m, place, places)` | copies (a last argument, if you have them: each one's sphere in the world, `{x, y, z, radius}`, not worked out again) |
| `cs.cast_all_skinned(&m, &skin, place, center, radius)` | a bent one; it stays within `radius` of `center` |
| `cs.cast_all_morphed(&m, &morph, skin_or_NULL, place, center, radius)` | one that changes shape |
| `[Wind, sway]light.cast_all_moved(&cs, &m, places, wind, reach)` | copies drawn by `gfx.draw_instanced_moved` |

- A texture and a number last, `..., leaves, 0.5f`, cut holes in any shadow.
- One cascade alone: `light.cast_cascade(&cs, k, ...)`.
- Your own draws: draw into `light.cascade_target(&cs, k)` with the camera
  `&cs.from[k]` and `light.depth`; `light.cascade_reaches(&cs, k, center,
  radius)` says if it's needed.
- In your own pixel function: `light.cascade_seen(world, map, to_map, spheres)`,
  0 in the shadow, 1 in the light. Its last argument, `fade`, blends one
  cascade into the next (0.4; 0 is a little faster, but its edge can be seen
  on the ground).

**Lamps and spotlights** share one texture, an atlas:

```c
#import std/gfx
#import std/gfx/light
#import std/vec

// once: light.Atlas a = light.atlas(4096, 512); defer a.release();    (64 tiles)
light.Tiles lamp_shadow(light.Atlas *a, vec.vec3 lamp, const gfx.Mesh *m, gfx.Transform place) {
    light.Tiles t = light.point_tiles(a, lamp, 10);      // 6 tiles; reaches 10 far
    if (t.count) light.cast_tiles(a, t, m, place);       // (0: the atlas is full)
    return t;
}
```

- Call `a.restart()` at the start of each frame.
- A spotlight takes one tile: `light.spot_tiles(&a, pos, dir, outer, range)`.
- Other casters: `cast_tiles_skinned`, `cast_tiles_morphed`,
  `cast_tiles_instanced`.
- Draw with `pbr.shade_atlas` (each light's tiles last), or in your own pixel
  function `light.atlas_seen(world, light_pos, a.map, a.to_map, a.rects, t)`.

## gfx/pbr: realistic light

Metal looks like metal, and bright things may be brighter than the screen. The
scene is drawn into a target that can hold bright light, and at the end a
*tone map* fits it to the screen.

```c
#import std/gfx
#import std/gfx/model
#import std/gfx/pbr
#import std/gfx/post
#import std/window

void show(window.Window *win, const model.Model *m, gfx.Camera cam) {   // m: model.FULL
    gfx.Target screen = gfx.window(win);
    pbr.Light suns[1] = {{.dir = {-0.4f, -1, -0.3f}, .strength = 3}};
    pbr.Sky sky[1] = {pbr.sky()};
    pbr.Frame f = {.samples = 4};                        // 4: smooth edges
    defer f.free();
    post.Bloom glow = {};
    defer glow.drop();
    gfx.Transform place = {};

    while (win.next()) {
        gfx.Target hdr = pbr.begin(&f, screen);
        for (size_t i = 0; i < m.parts.len; i++) {
            const model.Part *p = &m.parts[i];
            gfx.draw_mesh_with(hdr, &p.mesh, &cam, p.at(place), pbr.shade, suns, sky, cam.pos,
                               pbr.look_of(p), p.base_texture, p.look.normal_texture,
                               p.look.metal_texture, p.look.occlusion_texture,
                               p.look.emissive_texture, p.look.uvs);
        }
        post.bloom(&glow, f.hdr);                        // bright things glow
        pbr.finish(&f, screen, (pbr.Finish){.tone = pbr.AGX, .bloom = glow.out});
        win.show();
    }
}
```

- **Lights**: `pbr.SUN`, `pbr.POINT`, `pbr.SPOT`. A model's own:
  `pbr.lights(&g, place, out)`.
- **The end of a frame**: `pbr.end(&f, screen, exposure)` is the short way.
  `pbr.finish` takes `.exposure`, `.tone`, `.bloom`, `.bloom_mix` and
  `.auto_exposure`.
- **Tone maps**: `pbr.ACES` (default: strong contrast), `pbr.AGX` (soft
  highlights), `pbr.NEUTRAL` (colors stay as they are), `pbr.CLAMP` (none).
  `pbr.tone(rgb, kind)` works in GPU code too.
- **As a draw of your own** (in a batch, say): 6 corners of `pbr.screen_corner`,
  painted by `pbr.tone_map` with `{gpu.CORNER, f.hdr, exposure}`.

Other pixel functions, their extra arguments last:

| function | for |
|---|---|
| `pbr.shadowed` | a shadow map (`sh.map, sh.to_map`): the first light casts it |
| `pbr.shade_atlas` | shadows of lamps (`a.map, a.to_map, a.rects, tiles`) |
| `pbr.shade_env` | light from a photo of the surroundings |
| `pbr.shade_clustered` | hundreds of lamps |

**Light from a photo**: `pbr.Env env = pbr.environment(px, w, h, 256)` takes a
panorama (`image.load_hdr`); `defer env.drop();`. Give `env.specular,
env.diffuse, env.levels` to `pbr.shade_env`, where the sky was. In your own code:
`pbr.ambient_env`, `pbr.light_surface_env`; on the CPU `pbr.diffuse_at(&env, n)`.

**Hundreds of lamps**: each pixel looks only at the lamps near it.
`pbr.Clusters cl = pbr.clusters(16, 9, 24)` once (`cl.release()`), each frame
`pbr.cluster(&cl, &cam, aspect, w, h, lights)`. Give `cl.cells, cl.index,
cl.view` last to `pbr.shade_clustered`, which takes the suns and the lights apart.
In your own code: `pbr.cell_of(view, pixel, world, eye)`.

**Both sides**: a model's double-sided material (leaves, cloth, paper) is lit
right from behind too. For a look of your own: `look.double_sided = 1`.

**Only a color**: a model's part with no other textures than its color is drawn
faster: `pbr.look_of(p)` sees it (`p.only_color()`), and the others aren't read.
For a look of your own: `look.only_color = 1`; the textures you give in the
others' places don't matter then.

**Your own material**: `pbr.shade` is two steps. Take them apart and change
what's between them:

```c
#import std/gfx
#import std/gfx/pbr
#import std/gpu
#import std/vec

vec.vec4 wet(gfx.Corner c, const pbr.Light lights[..], const pbr.Sky sky[..], vec.vec3 eye,
             pbr.Look look, gpu.Texture base, gpu.Texture normal, gpu.Texture metal,
             gpu.Texture occl, gpu.Texture emis, const gfx.UV uvs[..]) {
    pbr.Surface s = pbr.surface_of(c, look, base, normal, metal, occl, emis, uvs);
    s.roughness = 0.1f;
    return pbr.light_surface(s, lights, sky, eye, 1);    // 1: not in a shadow
}
```

A `pbr.Surface` has `world`, `normal`, `albedo`, `alpha`, `metallic`,
`roughness`, `occlusion` and `emitted`. The smaller pieces: `pbr.incoming` (a
light as it arrives), `pbr.direct` (what one light gives), `pbr.ambient` (what
the sky gives), `pbr.ggx`, `pbr.smith`, `pbr.fresnel`, `pbr.env_brdf`,
`pbr.f0_of`.

## gfx/post: effects on the whole picture

| effect | how |
|---|---|
| **Bloom**: bright things glow | `post.Bloom b = {};` each frame `post.bloom(&b, f.hdr)`, then `.bloom = b.out` in `pbr.Finish`; `b.drop()`. `{.quarter = true}` takes less than half the time |
| **Exposure**: the eye gets used to the light | `post.Exposure e = {.speed = 1.5f, .key = 0.18f};` each frame `post.exposure(&e, f.hdr, dt)`, then `.auto_exposure = e.now`; `e.drop_exposure()` |
| **Smooth edges** (FXAA) | `post.fxaa(ldr, screen)`; `ldr` is a target that `pbr.finish` drew into |
| **Draw small, show large**, simple | `post.upscale(small, screen, sharpness)` |
| **Draw small, show large**, better (FSR 1) | `post.Fsr u = {};` each frame `post.fsr(&u, small, screen, 0.8f)`; `u.drop_fsr()`. Without the sharpening: `post.easu(small, screen)` |

## gltf and gfx/model: 3D models

`std/gltf` reads a glTF 2.0 file into plain data, with no GPU. `std/gfx/model`
makes it ready to draw.

```c
#import std/gfx
#import std/gfx/light
#import std/gfx/model
#import std/gltf

bool draw_file(gfx.Target t, const gfx.Camera *cam, const light.Sun suns[..]) {
    gltf.Model g = gltf.load("duck.glb");            // keep g as long as m: m uses its arrays
    defer g.free();
    model.Model m = model.of(&g);
    defer m.free();
    m.store();                                       // on the GPU, to stay
    gfx.Transform place = {};
    for (size_t i = 0; i < m.parts.len; i++) {
        model.Part *p = &m.parts[i];
        light.Look look = {.color = p.base_color};
        if (!gfx.draw_mesh_with(t, &p.mesh, cam, p.at(place), light.textured, suns, cam.pos, look,
                                p.base_texture)) return false;
    }
    return true;
}
```

**Loading**

- `model.of(&g)` takes the colors only. `model.of(&g, model.FULL)` takes every
  texture, for `gfx/pbr`.
- A third argument holds settings: `{.aniso = 16, .compress =
  model.COMPRESS_ALL, .cache = "folder"}`.
- Textures are compressed by default. `model.COMPRESS_DATA` leaves the colors
  alone and loads faster; `model.COMPRESS_NONE` compresses nothing.
- `.cache` keeps the compressed textures in a folder, so it's done once.

**Drawing**

- `model.draw(t, p, &cam, place, paint, ...)` draws any part, also bent ones,
  changing ones and copies.
- `model.back_to_front(&m, place, eye, order)` gives the see-through parts'
  order.
- `p.visible` false: the file hides it. `model.bounds(&m, &lo, &hi)`: its size.
  `model.cameras(&g, place, out)`: the file's cameras.

**Animation**: `gltf.animate(&g, k, seconds)` sets the pose of animation `k`, and
`model.update(&m, &g)` brings it to the parts.

**What's in the file**

- `g.meshes[i].parts[k]`: the arrays (`pos`, `normal`, `tangent`, `uv`, `color`,
  `index`), their size (`lo`, `hi`), `shape` (triangles, lines, points),
  `targets`, and `attributes` for all others.
- `g.nodes`: a place each. Change one, then `gltf.update(&g)`.
- `g.materials`, `g.textures`, `g.images`, `g.animations`, `g.skins`, `g.scenes`,
  `g.cameras`, `g.lights`, `g.variants`, `g.draws`.
- `.json` on each of them has what the file says beyond that.
- What couldn't be read is in `g.report` and `m.report`.

**Without gfx/model**: `gltf.draws_of(&g, k)` (a scene's draws),
`gltf.joint_matrices`, `gltf.skin_matrix`, `gltf.morph`, `gltf.uv_set(p, k)`,
`gltf.uv_at(ref, uv)`.

**Extensions**: `gltf.reads_extension(name)` says if one is read. These are:

- `KHR_mesh_quantization`, `KHR_texture_transform`, `KHR_lights_punctual`,
  `KHR_node_visibility`, `KHR_animation_pointer`, `EXT_mesh_gpu_instancing`
- `KHR_xmp_json_ld` (`gltf.xmp_of(&g, x.json)`)
- `KHR_materials_variants` (`gltf.material_for(p, v)`)
- `KHR_materials_` `unlit`, `emissive_strength`, `ior`, `dispersion`,
  `specular`, `clearcoat`, `transmission`, `volume`, `sheen`, `iridescence`,
  `anisotropy`, `diffuse_transmission`, `pbrSpecularGlossiness` (a material's
  `spec_gloss`). Each has `.on`, its numbers and its textures. Drawing them is
  up to your pixel function.

## gfx/stream: more textures than fit in memory

Each texture is a `.ktx2` file. Its small versions are always in memory; the
sharp ones are read while you come near, and dropped when there is no room.

```c
#import std/gfx
#import std/gfx/stream
#import std/gpu
#import std/window

void walk(window.Window *win, const gfx.Mesh *wall, gfx.Camera cam) {
    stream.Textures *s = stream.open({.limit_mb = 512});
    if (!s) return;
    defer s.close();
    gpu.Texture rock = s.add("rock.ktx2");           // (id 0: stream.why())
    gfx.Bounds around = wall.bounds();

    while (win.next()) {
        s.see(rock, around, &cam, (int)win.h, 1);    // seen this frame; 1: uv 0 .. 1 across it
        s.next();                                    // once a frame; never waits
        // ... draw with rock ...
        win.show();
    }
}
```

- `rock` stays the same texture all along; it only gets sharper.
- If what you see needs more than the limit, all of it gets a little less sharp
  (`s.blur` levels).
- `s.use(t, pixels)` instead of `see`: you say how large it is on the screen.
- `s.finish()` waits until everything is there. `s.drop(t)` removes one.
- To look at: `s.used`, `s.wanted`, `s.loading`.
- Settings: `{.limit_mb = 512, .small = 128, .upload_mb = 4, .threads = 2}`;
  these are the defaults.
- For a model: `model.of(&g, model.FULL, {.cache = "cache", .stream = s})`,
  each frame `model.see(&m, s, place, &cam, height)`. Close `s` after `m.free()`.

## gfx/terrain: a land drawn

Draws a [`std/land`](std.md#land) of any size: fine near the camera, coarse far
away, without cracks or jumps, and with only what's around it in memory.

```c
#import std/gfx
#import std/gfx/light
#import std/gfx/terrain
#import std/gpu
#import std/land
#import std/window

void fly(window.Window *win, land.Map *m, gfx.Camera cam, const light.Sun suns[..],
         const gpu.Texture looks[..]) {              // looks: a color and a normal texture a layer
    terrain.Terrain *t = terrain.open(m);
    if (!t) return;                                  // terrain.why()
    defer t.close();
    gfx.Target screen = gfx.window(win);
    terrain.Layer layers[2] = {{.size = 4}, {.size = 6, .upright = true}};   // grass, rock
    light.Look look = {};
    terrain.Grass grass = {.layer = 0, .wind = {0.4f, 0.1f}};

    while (win.next()) {
        t.look(&cam);                                // once a frame; never waits
        gfx.clear(screen, 0xffe8c8a0);
        terrain.draw_with(screen, t, &cam, terrain.lit, suns, cam.pos, look, t.map, looks, layers);
        terrain.draw_grass(screen, t, &cam, grass, light.shade, suns, cam.pos, look);
        win.show();
    }
}
```

- **Layers**, up to 8. `.size`: how much ground one texture covers.
  `.upright`: for cliffs, so the rock isn't stretched. Also `.roughness`,
  `.bumps`, and `.pattern` for paving (others are read larger far away, so
  their repeats don't show). `looks` may also be colors alone; make the
  textures `.repeat` and mipmapped.
- **Shadows**: `t.cast_all(&cs)` after `cs.fit`, and the pixel function
  `terrain.shadowed_cascades` with `cs.map, cs.to_map, cs.spheres` last. One
  map: `t.cast(into, &from)`.
- **Your own pixel function**: `terrain.Blend b = terrain.blend(c, map, looks,
  layers)` gives `.color`, `.normal` and `.roughness`. `terrain.cut(c, map)`
  only cuts the holes.
- **Grass** grows on one layer, not in holes or on cliffs. Settings: `.thick =
  40`, `.tall = 0.45f`, `.reach = 50`, `.low` and `.top` (its colors), `.wind`,
  `.time` (seconds). It casts no shadows yet.
- **A mirror's pass** (a pool) needs only what's seen through it: `t.only(&f)`
  before its draw, `f` a `gfx.Frustum` of that part (its planes: through the
  eye and the pool's edges); `t.only()` after it for all again.
- **Settings** of `terrain.open`: `{.limit_mb = 32, .detail = 3, .threads}`.
  `.detail`: how far each level of detail goes, in patches (64 cells). 6: four
  times the triangles; 1: far fewer, for a small land or a slow GPU (grass
  only grows on the finest level: keep that farther than its `.reach`).
- `t.finish(&cam)` waits until all is there: for a picture, or a camera that
  jumped.
- **Speed**: 450,000 triangles with 3 layers take 4 to 7 ms at 1080p on a
  Vega 8 (a laptop's GPU); the grass 2 ms.

`examples/terrain.c-l` puts it all together. The things standing on the land:
[`std/pieces`](std.md#pieces). Things rolling on it:
[`physics/ground`](std.md#physicsground).
