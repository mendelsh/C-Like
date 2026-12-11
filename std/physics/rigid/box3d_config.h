// Box3D's build switches as std builds it, before any of its headers (each
// file of the rigid module includes this first: a module's own #define
// would be renamed, a C header's isn't). box3d_all.c says why SSE2.
#ifndef BOX3D_DISABLE_AVX2
#define BOX3D_DISABLE_AVX2
#endif

// Always inlined (gcc, clang), after "static inline" on the module's
// private functions: Box3D's B3_FORCE_INLINE has static inline in it,
// which clc can't see in a macro (a split build makes a module's
// private function extern unless it is inline)
#if defined(__GNUC__) || defined(__clang__)
#define B3_ALWAYS_INLINE __attribute__((always_inline))
#else
#define B3_ALWAYS_INLINE
#endif
