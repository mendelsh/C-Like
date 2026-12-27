# Box3D, vendored

- From: https://github.com/erincatto/box3d (Erin Catto), MIT license (`LICENSE`, its own).
- Commit: `c49bcc63b0a4adabab43042cdcafd6cf9d5cedf3` (main, 2026-11-30: "fix wayland display scale (#242)");
  its only tag, v0.1.0, is June 2026's alpha.
- Taken: `src/` (its `.c`, `.h`, `.inl`) and `include/box3d/`, then ported, file by file, to
  the c-like files here (below); `src/` and `box3d/` are gone.
- Left out: its samples, tests, benchmark, `extern/`, docs, data, build files (CMake), and
  `src/box3d.natvis`, `src/box3d.pc.in`, `src/CMakeLists.txt`.
- How std builds it: all of it is c-like (below), no C files. The 4-wide solver on std/simd
  (SSE2, NEON or plain C: the same bits; `-DSTD_SIMD_SCALAR` for plain C on any CPU; Box3D's
  8-wide AVX2 build of it, `BOX3D_DISABLE_AVX2` off, is left for later). Float
  positions (Box3D's `BOX3D_DOUBLE_PRECISION` branches taken out).
- Updating: the port no longer follows Box3D's files one to one; a newer commit's changes are
  merged by hand (git diff between Box3D commits, applied to the .c-l files), then the tests
  (std_physics_rigid: the golden bits change only where Box3D's results do).
- Ported to c-like (the same steps in the same order: tests/std_physics_rigid_determinism gives the
  same bits), its `.c` gone from `src/`:
  - `constraint_graph.c` → `constraint_graph.c-l`
  - `solver_set.c` → `solver_set.c-l`
  - `contact_solver.c` → `contact_solver.c-l`
  - `solver.c` → `solver.c-l`
  - `island.c` → `island.c-l`
  - `contact.c` → `contact.c-l`
  - `body.c` → `body.c-l`
  - `shape.c` → `shape.c-l`
  - `joint.c` → `joint.c-l`
  - `distance_joint.c` → `distance_joint.c-l`
  - `motion_lock_joint.c` → `motion_lock_joint.c-l`
  - `motor_joint.c` → `motor_joint.c-l`
  - `mover_joint.c` → `mover_joint.c-l`
  - `parallel_joint.c` → `parallel_joint.c-l`
  - `pogo_joint.c` → `pogo_joint.c-l`
  - `prismatic_joint.c` → `prismatic_joint.c-l`
  - `revolute_joint.c` → `revolute_joint.c-l`
  - `spherical_joint.c` → `spherical_joint.c-l`
  - `tire_joint.c` → `tire_joint.c-l`
  - `weld_joint.c` → `weld_joint.c-l`
  - `wheel_joint.c` → `wheel_joint.c-l`
  - `aabb.c` → `aabb.c-l`
  - `distance.c` → `distance.c-l`
  - `manifold.c` → `manifold.c-l`
  - `convex_manifold.c` → `convex_manifold.c-l`
  - `triangle_manifold.c` → `triangle_manifold.c-l`
  - `hull.c` → `hull.c-l`
  - `sphere.c` → `sphere.c-l`
  - `capsule.c` → `capsule.c-l`
  - `mesh.c` → `mesh.c-l`
  - `height_field.c` → `height_field.c-l`
  - `compound.c` → `compound.c-l`
  - `mesh_contact.c` → `mesh_contact.c-l`
  - `dynamic_tree.c` → `dynamic_tree.c-l`
  - `broad_phase.c` → `broad_phase.c-l`
  - `physics_world.c` → `world.c-l`
  - `sensor.c` → `sensor.c-l`
  - `mover.c` → `mover.c-l`
  - `world_snapshot.c` → `world_snapshot.c-l`
  - `core.c` → `core.c-l`
  - `arena_allocator.c` → `arena_allocator.c-l`
  - `block_allocator.c` → `block_allocator.c-l`
  - `bitset.c` → `bitset.c-l`
  - `id_pool.c` → `id_pool.c-l`
  - `table.c` → `table.c-l`
  - `name_cache.c` → `name_cache.c-l`
  - `math_functions.c` → `math_functions.c-l`
  - `types.c` → `types.c-l`
  - `scheduler.c` → `scheduler.c-l`
  - `parallel_for.c` → `parallel_for.c-l`
  - `simd.c` → `simd.c-l`
  - `timer.c` → `timer.c-l` (on std/thread, std/time)
  - `recording.c` → `recording.c-l`
  - `replay.c` → `replay.c-l`
- The headers as c-like: each `src/X.h` and `box3d/X.h` with math types (or including
  one) is in `X.c-l` (after its includes; a new `X.c-l` for a header with no `.c`: `api.c-l` (Box3D's box3d.h),
  `collision.c-l`, `math_internal.c-l`, `simd_sse2.c-l`, `simd_neon.c-l`, `simd_scalar.c-l`,
  `simd_avx2.c-l`, `simd_wide.c-l`, `container.c-l`), and the `c.` names are gone but
  four: `b3Alloc`, `b3Free`, `b3GrowAlloc` (b3heap's, which rigid imports, calls
  them by their C names: std/physics/collision/counted's) and `b3InternalAssert`
  (`B3_ASSERT` is a C macro). `recording_ops.inl` is the macro `B3_REC_OPS(OP, ARG)`
  (recording.c-l); `contact_solver_wide.inl`, `convex_manifold_wide.inl` are `.c-l` files (4 wide).
- The rest: `box3d/base.h`, `config.h`, `constants.h`, `id.h` and `src/core.h`,
  `ctz.h`, `platform.h`, `algorithm.h`, `bitset.h`, `table.h` as c-like (base, core, ctz,
  platform, algorithm in `core.c-l`; `constants.c-l`, `id.c-l` new). On std where it does the
  same:
  - its hash maps (verstable.h, C macros) are std/map's (`b3heap/`: an allocator module on
    Box3D's b3Alloc, so its byte count still counts them);
  - `qsort.h` is std/sort: each of its four sorts a whole order (equal items are the same, so
    any sort gives Box3D's order);
  - `rapidhash.h` is std/hash (`hash.bytes(p, n, 0)`: the same rapidhash V3, the same values);
  - `ctz.h` is std/bits (`bits.lsb`, `bits.count`, `bits.next_pow2`); `B3_SWAP` is `mem.swap`;
  - the seq_cst atomics are std/atomic's (its MSVC load made a plain load and a barrier, as
    Box3D's was); the relaxed ones and prefetch stay in `core.c-l`.
  `box3d_config.h` is gone (its switch: core.c-l's AVX2 branch taken out).
- The SIMD layer is std/simd: `simd.h`, `simd_sse2.h`, `simd_neon.h`,
  `simd_scalar.h`, `simd_wide.h` (Box3D's `b3FloatW4` is `simd.f32x4`, `b3V32` `simd.f32x3`,
  `b3Vec3W4` `simd.vec3x4`; `b3AddW4` `simd.add`, `b3MulAddW4` `simd.mul_add`, `b3CrossV`
  `simd.cross3`, ...: std/simd.c-l's top lists them all). Its platform choice is std/simd's
  (`#if defined(simd.SSE2)`; Box3D's `B3_CPU_*`, `B3_SIMD_*`, `BOX3D_DISABLE_SIMD` gone). The
  plain-C masks are bit masks as SSE2's (Box3D's were 1.0 / 0.0: only combined, the same
  results). The box code (`b3AABBV`, the ray and triangle tests, `b3GetSIMDWidth`) stays in
  `simd.c-l`, on std/simd; `simd_sse2.c-l`, `simd_neon.c-l`, `simd_scalar.c-l`,
  `simd_avx2.c-l`, `simd_wide.c-l` are gone.
- The dynamic tree is std/physics/space/bvh: `dynamic_tree.c` and `types.h`'s tree
  part (`b3DynamicTree` is `bvh.Tree`, `b3TreeNode` `bvh.Node`, `b3TreeStats` `bvh.Stats`;
  `b3DynamicTree_Query(&t, ...)` is `t.query(...)`, `B3_MOVED_NODE` `bvh.MOVED_NODE`, ...).
  The box (`b3AABB`) is `space.Box {lo, hi}`, `b3RayCastInput` `space.Ray`, `b3BoxCastInput`
  `space.BoxCast` (rigid keeps the C names as typedefs of them for now); the box SIMD code
  (`b3AABBV`, `b3OverlapV`, `b3UnionV`, `b3TestBoundsRayOverlap`) is space's (`space.BoxV`,
  `space.overlap_v`, `space.merge_simd`, `space.ray_overlaps`). `B3_ENABLE_VALIDATION`'s
  tree checks are `-DSTD_BVH_VALIDATE`. The tree's memory is std/mem's aligned memory.
- The math is std/vec's: `b3Vec3`, `b3Quat`, `b3Matrix3`, `b3Transform` are `vec.vec3`,
  `vec.quat`, `vec.mat3`, `vec.transform`; `b3Add(a, b)` is `a + b`, `b3MulSV(s, v)` `s * v`,
  `b3MulAdd(a, s, b)` `a + s * b`, `b3Dot` `a @ b`, `b3MulMV(m, v)` `m @ v`, `b3Cross` `vec.cross`,
  `b3RotateVector` `vec.quat_rotate`, `b3TransformPoint` `vec.transform_point`, ... (std/vec took
  Box3D's order of the arithmetic). Planes, segment distance, `b3Atan2`, `b3ComputeCosSin`,
  inertia and the AABB helpers keep their b3 names in `math_functions.c-l` for now.
- The collision geometry is std/physics/collision: `aabb`, `sphere`, `capsule`, `hull`,
  `mesh`, `height_field`, `compound`, `distance`, `manifold`, `convex_manifold(_wide)`,
  `triangle_manifold`, `math_internal`, the API of `collision.h`, `types.h`'s shape, query and
  manifold types, and the math collision uses from `math_functions` (planes, segment distance,
  inertia, `b3Atan2`, ...), `simd` (the triangle tests, the SIMD width) and `constants`
  (`B3_LINEAR_SLOP`, ...). In c-like names: types `b3Foo` are `collision.Foo` (`b3HullData`
  `collision.HullData`), functions `b3FooBar` `collision.foo_bar` (AABB as box:
  `b3ComputeHullAABB` is `collision.compute_hull_box`), enum values `b3_fooBar`
  `collision.FOO_BAR`, macros `B3_FOO` `collision.FOO`, fields snake_case (`pointCount` is
  `point_count`, also in rigid's own structs of the same field names). The AABB helpers are
  space's (`b3AABB_Union` `space.merge`, `b3AABB_Transform` `space.transform`, ...). Box3D's
  memory (`b3Alloc`: counted, the user's allocator) is std/physics/collision/counted (`b3heap/`
  is its `counted.Heap`); its log and length units are collision's (`collision.log_message`,
  `collision.length_units_per_meter`); rigid's `b3SetAllocator`, `b3SetLogFcn`,
  `b3SetLengthUnitsPerMeter` set them. `B3_ASSERT` is `assert` there, `B3_VALIDATE`
  `-DSTD_COLLISION_VALIDATE`. `mesh_contact.c-l` (it needs the world) stays in rigid.
- The scheduler and parallel for are std/thread's: `b3Scheduler` is `thread.Pool`
  (`b3CreateScheduler` `thread.pool(workers, B3_MAX_TASKS)`, `b3SchedulerEnqueueTask` /
  `b3SchedulerFinishTask` `p.add` / `p.finish` behind the world's task callbacks, `b3ResetScheduler`
  `p.reset()`), `b3ParallelForShared` is `thread.Blocks` (the same block sizes; its loop
  `b.work(worker)`), `b3Semaphore` is `thread.Semaphore`. `scheduler.c-l` is gone; `timer.c-l`
  keeps the clock and `b3Mutex`.
- The bitset, id pool, block allocator, stack and arena are std's: `b3BitSet` is
  `bitset.Set`, `b3IdPool` `ids.Pool`, `b3BlockAllocator` `slab.Slab`, `b3Stack` `lifo.Stack`,
  `b3Arena` `frame.Frame`, each on Box3D's memory (rigid's `BitSet`, `IdPool`, `Slab`, `Stack`,
  `Frame`: `[ALLOC = counted.Heap]`). Calls are receivers: `b3SetBit(&s, i)` is `s.set(i)` (`bitset`
  is not Box3D's code; the others are),
  `b3SetBitCountAndClear` `resize`, `b3InPlaceUnion` `merge`, `b3AllocId` / `b3FreeId` `take` /
  `put`, `b3AllocateElement` / `b3FreeElement` `take` / `put`, `b3StackAlloc` / `b3StackFree`
  `push` / `pop`, `b3Bump` `bump`, `b3ArenaSync` `sync`. `arena_allocator.c-l`,
  `block_allocator.c-l`, `id_pool.c-l` and `bitset.c-l` are gone.
- Its names are c-like's, made by a script from Box3D's: no `b3`. Types `b3Foo` are
  `Foo` (`b3BodyDef` `BodyDef`), with the handles taking the short names: `b3WorldId` is `World`,
  `b3BodyId` `Body`, `b3ShapeId` `Shape`, `b3JointId` `Joint`, `b3ContactId` `Contact`, and Box3D's
  records of them `WorldData`, `BodyData`, `ShapeData`, `JointData`, `ContactData` (its public
  `b3ContactData` is `ContactInfo`); each kind of joint's handle is a typedef of `Joint`
  (`RevoluteJoint`, ...; its record `RevoluteJointData`), and `create_revolute_joint` gives one.
  The API's `b3Class_Method(id, ...)` is `method(Class id, ...)`, called on the handle with "Get"
  dropped: `b3Body_GetPosition(id)` is `id.position()`, `b3RevoluteJoint_SetSpringHertz(j, h)`
  `j.set_spring_hertz(h)`, `b3DestroyBody(id)` `id.destroy()` (one name, a version for each type). Other functions snake_case (`b3MakeRot` `make_rot`, `b3RecDispatch_X`
  `rec_dispatch_X`: the recording's `##` families keep their op names), enum values `b3_staticBody`
  `STATIC_BODY`, macros `B3_ASSERT` `ASSERT`, constants `b3_nullBodyId` `NULL_BODY`, Box3D's
  containers `b3Array_Push` `array_push` (`Array_BodyData`, as collision's). No `typedef struct`.
  The bridges went: `b3Pos` is `vec.vec3`, `b3WorldTransform` `vec.transform`, `b3AABB`
  `space.Box`, `b3RayCastInput` `space.Ray`, `b3BoxCastInput` `space.BoxCast`. Build flags:
  `BOX3D_VALIDATE` is `STD_RIGID_VALIDATE`, `B3_ENABLE_ASSERT` `STD_RIGID_ASSERT`. The easy way in
  (`rigid.new_world`, `w.add(rigid.solid(...))`) gives Box3D's own handles (no second World).
  Fields, parameters and locals are snake_case too (`linearVelocity` is
  `linear_velocity`, `bodyId` `body_id`).
- Added here, not Box3D's: `gpu_solver.c-l`, the substeps on the GPU (`w.enable_gpu`):
  Box3D's convex constraints unpacked a contact a lane (`gpu_pack_convex_w4` / `_w8` in the wide
  files), its warm start, push, relax, restitution and integration as std/gpu functions, one
  batch a step.
