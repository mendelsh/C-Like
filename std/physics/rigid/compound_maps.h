// Box3D's maps for baking a compound (from its src/compound.c, Erin Catto,
// MIT: LICENSE): meshes and materials, each kept once by its bytes. Stays
// C: verstable.h is a template of C macros set just before its #include
// (a .c-l file's #define is its module's: cl_module_..._NAME, which the
// header wouldn't see); its functions are static inline, one copy a unit.
#ifndef B3_COMPOUND_MAPS_H
#define B3_COMPOUND_MAPS_H
#include "box3d_config.h"
#include "src/core.h"
#include "box3d/collision.h"
#include <string.h>

static inline size_t vt_wyhash(const void *key, size_t len);

static inline uint64_t b3HashMesh(const b3MeshData *mesh) {
    return vt_wyhash(mesh, mesh->byteCount);
}

static inline bool b3CompareMeshes(const b3MeshData *mesh1, const b3MeshData *mesh2) {
    if (mesh1 == mesh2) return true;
    if (mesh1->byteCount != mesh2->byteCount) return false;
    return memcmp(mesh1, mesh2, mesh1->byteCount) == 0;
}

#define NAME b3MeshMap
#define KEY_TY const b3MeshData*
#define VAL_TY int
#define HASH_FN b3HashMesh
#define CMPR_FN b3CompareMeshes
#define MALLOC_FN b3Alloc
#define FREE_FN b3Free
#include "src/verstable.h"

_Static_assert(sizeof(b3SurfaceMaterial) == 40, "review padding");

static inline uint64_t b3HashMaterial(const b3SurfaceMaterial *material) {
    B3_ASSERT(material->padding == 0);
    return vt_wyhash(material, sizeof(b3SurfaceMaterial));
}

static inline bool b3CompareMaterials(const b3SurfaceMaterial *mat1, const b3SurfaceMaterial *mat2) {
    B3_ASSERT(mat1->padding == 0 && mat2->padding == 0);
    if (mat1 == mat2) return true;
    return memcmp(mat1, mat2, sizeof(b3SurfaceMaterial)) == 0;
}

#define NAME b3MaterialMap
#define KEY_TY const b3SurfaceMaterial*
#define VAL_TY int
#define HASH_FN b3HashMaterial
#define CMPR_FN b3CompareMaterials
#define MALLOC_FN b3Alloc
#define FREE_FN b3Free
#include "src/verstable.h"

#endif
