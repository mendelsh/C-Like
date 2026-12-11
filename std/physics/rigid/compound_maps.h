// Box3D's maps for baking a compound (from its src/compound.c, Erin Catto,
// MIT: LICENSE): meshes and materials, each kept once by its bytes. Stays
// C: verstable.h is a template of C macros set just before its #include
// (a .c-l file's #define is its module's). Keys are const void * (the
// types are the module's: C here doesn't know them; a mesh's size comes
// from compound.c-l). Static inline: one copy a unit.
#ifndef B3_COMPOUND_MAPS_H
#define B3_COMPOUND_MAPS_H
#include "box3d_config.h"
#include "src/core.h"

#include <string.h>

// compound.c-l's: a mesh's size in bytes (b3MeshData.byteCount)
int b3MeshByteCount(const void *mesh);
#define B3_MATERIAL_BYTES 40           // sizeof(b3SurfaceMaterial): compound.c-l checks it

static inline size_t vt_wyhash(const void *key, size_t len);

static inline uint64_t b3HashMeshKey(const void *mesh) {
    return vt_wyhash(mesh, (size_t)b3MeshByteCount(mesh));
}

static inline bool b3CompareMeshKeys(const void *mesh1, const void *mesh2) {
    if (mesh1 == mesh2) return true;
    int n = b3MeshByteCount(mesh1);
    if (n != b3MeshByteCount(mesh2)) return false;
    return memcmp(mesh1, mesh2, (size_t)n) == 0;
}

static inline uint64_t b3HashMaterialKey(const void *material) {
    return vt_wyhash(material, B3_MATERIAL_BYTES);
}

static inline bool b3CompareMaterialKeys(const void *mat1, const void *mat2) {
    if (mat1 == mat2) return true;
    return memcmp(mat1, mat2, B3_MATERIAL_BYTES) == 0;
}

#define NAME b3MeshMap
#define KEY_TY const void*
#define VAL_TY int
#define HASH_FN b3HashMeshKey
#define CMPR_FN b3CompareMeshKeys
#define MALLOC_FN b3Alloc
#define FREE_FN b3Free
#include "src/verstable.h"

#define NAME b3MaterialMap
#define KEY_TY const void*
#define VAL_TY int
#define HASH_FN b3HashMaterialKey
#define CMPR_FN b3CompareMaterialKeys
#define MALLOC_FN b3Alloc
#define FREE_FN b3Free
#include "src/verstable.h"

#endif
