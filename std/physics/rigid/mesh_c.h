// mesh.c-l's C part (from Box3D's src/mesh.c, Erin Catto, MIT: LICENSE):
// what C macros make. Box3D's growing arrays are types b3DeclareArray(T)
// makes (clc reads a C header's text, not what its macros make: in
// mesh.c-l they're written b3DynamicArray_T), naming struct T, so the two
// structs of its own go here too; and the vertex map (verstable.h: a
// template of C macros set just before its #include; a .c-l file's
// #define is its module's, cl_module_..._NAME, which the header wouldn't
// see). Its functions are static inline: one copy a unit.
#ifndef B3_MESH_C_H
#define B3_MESH_C_H
#include "box3d_config.h"
#include "src/container.h"
#include "src/core.h"
#include "box3d/collision.h"

// Node for a vertex linked list
typedef struct b3VertexNode {
    int32_t vertexIndex;
    int nextNodeIndex;
} b3VertexNode;

typedef struct b3Primitive {
    b3AABB aabb;
    b3Vec3 center;
    int triangleIndex;
    int8_t binIndex[3];
} b3Primitive;

b3DeclareArray(b3VertexNode);
b3DeclareArray(b3MeshNode);
b3DeclareArray(b3MeshTriangle);
b3DeclareArray(b3Vec3);
b3DeclareArray(b3Primitive);
b3DeclareArrayNative(uint8_t);

#define NAME b3VertexMap
#define KEY_TY uint64_t
#define VAL_TY int
#define HASH_FN vt_hash_integer
#define CMPR_FN vt_cmpr_integer
#define MALLOC_FN b3Alloc
#define FREE_FN b3Free
#include "src/verstable.h"

#endif
