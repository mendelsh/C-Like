// mesh.c-l's vertex map for welding (from Box3D's src/mesh.c, Erin Catto,
// MIT: LICENSE). Stays C: verstable.h is a template of C macros set just
// before its #include (a .c-l file's #define is its module's); its
// functions are static inline, one copy a unit.
#ifndef B3_MESH_MAP_H
#define B3_MESH_MAP_H
#include "box3d_config.h"
#include "src/core.h"

#define NAME b3VertexMap
#define KEY_TY uint64_t
#define VAL_TY int
#define HASH_FN vt_hash_integer
#define CMPR_FN vt_cmpr_integer
#define MALLOC_FN b3Alloc
#define FREE_FN b3Free
#include "src/verstable.h"

#endif
