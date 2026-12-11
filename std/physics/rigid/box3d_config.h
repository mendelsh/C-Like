// Box3D's build switches as std builds it, before any of its headers (each
// file of the rigid module includes this first: a module's own #define
// would be renamed, a C header's isn't). box3d_all.c says why SSE2.
#ifndef BOX3D_DISABLE_AVX2
#define BOX3D_DISABLE_AVX2
#endif
