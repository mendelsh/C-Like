// Box3D's build switches as std builds it, before any of its headers (each
// file of the rigid module includes this first: a module's own #define
// would be renamed, a C header's isn't). box3d_all.c says why SSE2.
#ifndef BOX3D_DISABLE_AVX2
#define BOX3D_DISABLE_AVX2
#endif

// MSVC: fopen and fscanf, not fopen_s and fscanf_s (the height field's and
// the recording's files; the same for numbers and bytes). Here, once: the
// module's files include this first (a #define in each would start a new
// section of clc's C each time).
#if defined(_WIN32) && !defined(_CRT_SECURE_NO_WARNINGS)
#define _CRT_SECURE_NO_WARNINGS
#endif

// pi (Box3D's math_functions.h had it; box3d/constants.h, which stays C,
// uses it: so C's, here)
#define B3_PI 3.14159265359f
