// Box3D's b3HullMap (from its src/hull.h and src/hull.c, Erin Catto, MIT:
// LICENSE): hulls kept once by their bytes. Stays C: verstable.h is a
// template of C macros set just before it is included (a .c-l file's
// #define is its module's, cl_module_..._NAME, which the header wouldn't
// see). Keys are hulls as const void * (b3HullData is the module's type:
// C here doesn't know it); hull.c-l's b3HashHullKey and b3CompareHullKeys
// read them. Every .c-l that uses the map includes this (the declarations);
// box3d_all.c defines B3_HULL_MAP_IMPLEMENTATION first (the functions,
// once).
#ifndef B3_HULL_MAP_H
#define B3_HULL_MAP_H
#include "box3d_config.h"
#include "src/core.h"

uint64_t b3HashHullKey(const void *hull);
bool b3CompareHullKeys(const void *hull1, const void *hull2);

#define NAME b3HullMap
#define KEY_TY const void*
#define VAL_TY int
#define HEADER_MODE
#include "src/verstable.h"
#endif

#if defined(B3_HULL_MAP_IMPLEMENTATION) && !defined(B3_HULL_MAP_IMPLEMENTED)
#define B3_HULL_MAP_IMPLEMENTED
#define NAME b3HullMap
#define KEY_TY const void*
#define VAL_TY int
#define HASH_FN b3HashHullKey
#define CMPR_FN b3CompareHullKeys
#define MALLOC_FN b3Alloc
#define FREE_FN b3Free
#define IMPLEMENTATION_MODE
#include "src/verstable.h"
#endif
