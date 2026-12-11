// Box3D (src/, box3d/: SOURCE.md says which, from where) as one C unit:
// its sources one after another, unchanged. Box3D builds them as files of
// their own; together, three static functions of mesh.c share their names
// with dynamic_tree.c's: mesh.c's are renamed here, around it.
//
// SIMD: Box3D's SSE2 path (4 wide), not its AVX2 one (8 wide): wide8.c
// needs to be a unit of its own (core.h decides AVX2 by the width its
// first includer set, and simd_wide.h is #pragma once: one width a unit;
// MSVC also needs /arch:AVX2 on that file alone). BOX3D_DISABLE_AVX2 is
// Box3D's own switch.
#if !defined(BOX3D_DISABLE_AVX2)
#define BOX3D_DISABLE_AVX2
#endif
// Windows: timer.c includes windows.h; its min / max and near / far
// macros would reach the code after it (in a -release build's one C file).
#if defined(_WIN32) && !defined(NOMINMAX)
#define NOMINMAX
#endif
// Box3D builds with -Wno-unused-value (its asserts' commas), and without
// -Werror (gcc's -Wmaybe-uninitialized, a guess at -O1 and up, finds one
// in distance.c): the same here, for its code only (a program's -Wall
// -Wextra -Werror still sees its own)
// Windows: its files define _CRT_SECURE_NO_WARNINGS before their fopen,
// too late in one unit (stdio.h is in already): fopen's "deprecated" too.
#if defined(__GNUC__) || defined(__clang__)     // (clang for Microsoft's ABI: no __GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-value"
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#endif

#include "src/aabb.c"
#include "src/arena_allocator.c"
#include "src/bitset.c"
#include "src/block_allocator.c"
#include "src/body.c"
#include "src/broad_phase.c"
#include "src/capsule.c"
#include "src/compound.c"
#include "src/constraint_graph.c"
#include "src/contact.c"
#include "src/contact_solver.c"
#include "src/convex_manifold.c"
#include "src/core.c"
#include "src/distance.c"
#include "src/distance_joint.c"
#include "src/dynamic_tree.c"
#include "src/height_field.c"
#include "src/hull.c"
#include "src/id_pool.c"
#include "src/island.c"
#include "src/joint.c"
#include "src/manifold.c"
#include "src/math_functions.c"
#undef B3_LEAF_NODE                    // (dynamic_tree.c's; mesh.c has its own)
#define b3IsLeaf b3MeshIsLeaf
#define b3GetLeftChild b3MeshGetLeftChild
#define b3GetNodeHeight b3MeshGetNodeHeight
#include "src/mesh.c"
#undef b3IsLeaf
#undef b3GetLeftChild
#undef b3GetNodeHeight
#include "src/mesh_contact.c"
#include "src/motion_lock_joint.c"
#include "src/motor_joint.c"
#include "src/mover.c"
#include "src/mover_joint.c"
#include "src/name_cache.c"
#include "src/parallel_for.c"
#include "src/parallel_joint.c"
#include "src/physics_world.c"
#include "src/pogo_joint.c"
#include "src/prismatic_joint.c"
#include "src/recording.c"
#include "src/replay.c"
#include "src/revolute_joint.c"
#include "src/scheduler.c"
#include "src/sensor.c"
#include "src/shape.c"
#include "src/simd.c"
#include "src/solver.c"
#include "src/solver_set.c"
#include "src/sphere.c"
#include "src/spherical_joint.c"
#include "src/table.c"
#include "src/timer.c"
#if defined(_WIN32)
#undef near
#undef far
#endif
#include "src/tire_joint.c"
#include "src/triangle_manifold.c"
#include "src/types.c"
#include "src/weld_joint.c"
#include "src/wheel_joint.c"
#include "src/wide4.c"
#undef B3_SIMD_WIDTH                   // (wide4.c's)
#include "src/wide8.c"
#include "src/world_snapshot.c"

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif
