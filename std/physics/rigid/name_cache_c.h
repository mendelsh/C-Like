// name_cache.c-l's map of name ids (from Box3D's src/name_cache.c, Erin
// Catto, MIT: LICENSE). Stays C: verstable.h is a template of C macros set
// just before its #include (a .c-l file's #define is its module's); its
// functions are static inline, one copy a unit.
#ifndef B3_NAME_CACHE_C_H
#define B3_NAME_CACHE_C_H
#include "box3d_config.h"
#include "src/core.h"

#define NAME b3NameMap
#define KEY_TY uint32_t
#define VAL_TY int
#define HASH_FN vt_hash_integer
#define CMPR_FN vt_cmpr_integer
#define MALLOC_FN b3Alloc
#define FREE_FN b3Free
#include "src/verstable.h"

#endif
