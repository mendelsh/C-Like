// recording.c-l's and replay.c-l's C part (from Box3D's src/recording.c
// and src/replay.c, Erin Catto, MIT: LICENSE): their hash maps
// (verstable.h, a template of C macros set just before its #include; a
// .c-l file's #define is its module's). Static inline: one copy a unit.
#ifndef B3_RECORDING_C_H
#define B3_RECORDING_C_H
#include "box3d_config.h"
#include "src/core.h"
#include "src/replay.h"

#define NAME b3GeometryHashMap
#define KEY_TY uint64_t
#define VAL_TY uint32_t
#define HASH_FN vt_hash_integer
#define CMPR_FN vt_cmpr_integer
#define MALLOC_FN b3Alloc
#define FREE_FN b3Free
#include "src/verstable.h"

// Tag key to tag index, so interning a query tag is O(1) rather than a linear scan over the tag table.
#define NAME b3RecTagMap
#define KEY_TY uint64_t
#define VAL_TY uint32_t
#define HASH_FN vt_hash_integer
#define CMPR_FN vt_cmpr_integer
#define MALLOC_FN b3Alloc
#define FREE_FN b3Free
#include "src/verstable.h"

#define NAME b3RecTagLookup
#define KEY_TY uint64_t
#define VAL_TY uint32_t
#define HASH_FN vt_hash_integer
#define CMPR_FN vt_cmpr_integer
#define MALLOC_FN b3Alloc
#define FREE_FN b3Free
#include "src/verstable.h"

// replay.c-l's: reads one record and calls its b3RecDispatch_Name
// (recording_ops.c). -1 at the end of the stream, or when it is broken.
int b3RecDispatchOne(b3RecReader *rdr);

#endif
