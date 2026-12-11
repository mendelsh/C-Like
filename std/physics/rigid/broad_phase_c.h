// broad_phase.c-l's C part (from Box3D's src/broad_phase.c, Erin Catto,
// MIT: LICENSE): the cross-pair task's context, which src/broad_phase.h
// names by its C tag (struct b3CrossContext*): a struct a .c-l file
// defines is its module's in C (cl_module_..._b3CrossContext).
#ifndef B3_BROAD_PHASE_C_H
#define B3_BROAD_PHASE_C_H
#include "box3d_config.h"
#include "src/dynamic_tree.h"

typedef struct b3World b3World;

typedef struct b3NodePair {
    b3TreeNode a;
    b3TreeNode b;
} b3NodePair;

#define B3_CROSS_SEED_COUNT 64
_Static_assert((B3_CROSS_SEED_COUNT & (B3_CROSS_SEED_COUNT - 1)) == 0, "must be power of 2");

typedef struct b3CrossContext {
    b3World *world;
    b3NodePair seeds[2 * B3_CROSS_SEED_COUNT];
    int staticSeedCount;
    int crossMoveCount;
    int dynamicMoveCount;
    bool checkCompounds;
} b3CrossContext;

#endif
