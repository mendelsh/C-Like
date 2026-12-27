/* After miniaudio.c: on Windows it includes windows.h, whose near and far
   are empty macros: they would take those names away from the rest of the
   program (all modules are one C file with clc -emit-c and -release).
   FAR and NEAR, which windows.h's own macros use, stay empty. */
#ifdef _WIN32
#undef near
#undef far
#undef NEAR
#undef FAR
#define NEAR
#define FAR
#endif
