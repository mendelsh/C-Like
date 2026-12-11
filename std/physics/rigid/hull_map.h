// Box3D's b3HullMap, its implementation (box3d_all.c includes this: one C
// unit has it): verstable.h is a template of C macros set just before it
// is included, so it stays C (a macro a .c-l file defines is the
// module's, cl_module_..._NAME, which the header wouldn't see). Its hash
// and compare functions are hull.c-l's, by their C names.
#include "box3d_config.h"
#include "src/core.h"
#include "src/hull.h"
#define NAME b3HullMap
#define KEY_TY const b3HullData*
#define VAL_TY int
#define HASH_FN b3HashHullData
#define CMPR_FN b3CompareHullData
#define MALLOC_FN b3Alloc
#define FREE_FN b3Free
#define IMPLEMENTATION_MODE
#include "src/verstable.h"
