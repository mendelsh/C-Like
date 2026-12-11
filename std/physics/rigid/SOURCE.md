# Box3D, vendored

- From: https://github.com/erincatto/box3d (Erin Catto), MIT license (`LICENSE`, its own).
- Commit: `c49bcc63b0a4adabab43042cdcafd6cf9d5cedf3` (main, 2026-11-30: "fix wayland display scale (#242)");
  its only tag, v0.1.0, is June 2026's alpha.
- Taken: `src/` (its `.c`, `.h`, `.inl`) as `src/`, and `include/box3d/` as `box3d/` (so its
  `#include "box3d/..."` finds them, clc compiling with `-I` this folder). Nothing in them changed.
- Left out: its samples, tests, benchmark, `extern/`, docs, data, build files (CMake), and
  `src/box3d.natvis`, `src/box3d.pc.in`, `src/CMakeLists.txt`.
- How std builds it: all of it is c-like now (below) except a few C headers: `box3d/base.h`,
  `config.h`, `constants.h`, `id.h`, and `src/algorithm.h`, `bitset.h`, `core.h`, `ctz.h`,
  `platform.h`, `qsort.h`, `rapidhash.h`, `table.h`, `verstable.h` (no math types in them; their
  macros are C's), and what C macros make: the hash maps (`hull_map.h`, `compound_maps.h`,
  `mesh_map.h`, `name_cache_c.h`, `recording_c.h`: verstable.h instantiated, keys `const void *`
  where the type is the module's); `box3d_all.c` has the hull map's functions. SSE2 path
  (`BOX3D_DISABLE_AVX2`: the 4-wide solver only; Box3D's 8-wide AVX2 build of it is left for
  later). Float positions (Box3D's `BOX3D_DOUBLE_PRECISION` branches taken out).
- Updating: the port no longer follows Box3D's files one to one; a newer commit's changes are
  merged by hand (git diff between Box3D commits, applied to the .c-l files), then the tests
  (std_physics_rigid: the golden bits change only where Box3D's results do).
- Ported to c-like (the same steps in the same order: tests/std_physics_rigid_determinism gives the
  same bits), its `.c` gone from `src/` and from `box3d_all.c`:
  - `constraint_graph.c` → `constraint_graph.c-l` (step 242)
  - `solver_set.c` → `solver_set.c-l` (step 243)
  - `contact_solver.c` → `contact_solver.c-l` (step 243)
  - `solver.c` → `solver.c-l` (step 244)
  - `island.c` → `island.c-l` (step 245)
  - `contact.c` → `contact.c-l` (step 245)
  - `body.c` → `body.c-l` (step 246)
  - `shape.c` → `shape.c-l` (step 246)
  - `joint.c` → `joint.c-l` (step 247)
  - `distance_joint.c` → `distance_joint.c-l` (step 247)
  - `motion_lock_joint.c` → `motion_lock_joint.c-l` (step 247)
  - `motor_joint.c` → `motor_joint.c-l` (step 247)
  - `mover_joint.c` → `mover_joint.c-l` (step 247)
  - `parallel_joint.c` → `parallel_joint.c-l` (step 247)
  - `pogo_joint.c` → `pogo_joint.c-l` (step 247)
  - `prismatic_joint.c` → `prismatic_joint.c-l` (step 247)
  - `revolute_joint.c` → `revolute_joint.c-l` (step 247)
  - `spherical_joint.c` → `spherical_joint.c-l` (step 247)
  - `tire_joint.c` → `tire_joint.c-l` (step 247)
  - `weld_joint.c` → `weld_joint.c-l` (step 247)
  - `wheel_joint.c` → `wheel_joint.c-l` (step 247)
  - `aabb.c` → `aabb.c-l` (step 248)
  - `distance.c` → `distance.c-l` (step 248)
  - `manifold.c` → `manifold.c-l` (step 248)
  - `convex_manifold.c` → `convex_manifold.c-l` (step 248)
  - `triangle_manifold.c` → `triangle_manifold.c-l` (step 248)
  - `hull.c` → `hull.c-l` (step 248)
  - `sphere.c` → `sphere.c-l` (step 248)
  - `capsule.c` → `capsule.c-l` (step 248)
  - `mesh.c` → `mesh.c-l` (step 249)
  - `height_field.c` → `height_field.c-l` (step 249)
  - `compound.c` → `compound.c-l` (step 249)
  - `mesh_contact.c` → `mesh_contact.c-l` (step 249)
  - `dynamic_tree.c` → `dynamic_tree.c-l` (step 250)
  - `broad_phase.c` → `broad_phase.c-l` (step 250)
  - `physics_world.c` → `physics_world.c-l` (step 250)
  - `sensor.c` → `sensor.c-l` (step 250)
  - `mover.c` → `mover.c-l` (step 250)
  - `world_snapshot.c` → `world_snapshot.c-l` (step 250)
  - `core.c` → `core.c-l` (step 251)
  - `arena_allocator.c` → `arena_allocator.c-l` (step 251)
  - `block_allocator.c` → `block_allocator.c-l` (step 251)
  - `bitset.c` → `bitset.c-l` (step 251)
  - `id_pool.c` → `id_pool.c-l` (step 251)
  - `table.c` → `table.c-l` (step 251)
  - `name_cache.c` → `name_cache.c-l` (step 251)
  - `math_functions.c` → `math_functions.c-l` (step 251)
  - `types.c` → `types.c-l` (step 251)
  - `scheduler.c` → `scheduler.c-l` (step 251)
  - `parallel_for.c` → `parallel_for.c-l` (step 251)
  - `simd.c` → `simd.c-l` (step 251)
  - `timer.c` → `timer.c-l` (step 252: on std/thread, std/time)
  - `recording.c` → `recording.c-l` (step 253)
  - `replay.c` → `replay.c-l` (step 253)
- The headers as c-like (step 254): each `src/X.h` and `box3d/X.h` with math types (or including
  one) is in `X.c-l` (after its includes; a new `X.c-l` for a header with no `.c`: `box3d.c-l`,
  `collision.c-l`, `math_internal.c-l`, `simd_sse2.c-l`, `simd_neon.c-l`, `simd_scalar.c-l`,
  `simd_avx2.c-l`, `simd_wide.c-l`, `container.c-l`), and the `c.` names are gone except where a
  C header above declares the function. `recording_ops.inl` is the macro `B3_REC_OPS(OP, ARG)`
  (recording.c-l); `contact_solver_wide.inl`, `convex_manifold_wide.inl` are `.c-l` files (4 wide).
