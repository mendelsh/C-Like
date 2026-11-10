#pragma once

#include "load.h"
#include "util.h"

// The order of the C output. A group of files (one file, or all the
// files of one module) is written in 5 parts:
//
//     1. # lines (#include, #define, ...), import / module comments
//     2. types: first "typedef struct point point;" for every struct and
//        union, then typedefs, structs, unions and enums, sorted by use
//        (a struct holding another one by value comes after it)
//     3. a prototype of every function (its head as written + ;), and
//        the prototypes written in the code
//     4. variables, sorted by use (int *p = &x;  -> x first). A cycle
//        (a = &b, b = &a) gets a declaration without its start value
//        first: int *b;  (a C "tentative definition")
//     5. function bodies
//
// So a function can be called above where it is written (or in another
// file of the module), with no hand-written prototype.
//
// Generic versions go in too: struct versions with the types, function
// versions' prototypes with the prototypes, their bodies with the bodies.
//
// An #if ... #endif group (at the top level) moves as one piece, to the
// latest part of what is in it (# lines only: 1; types: 2; variables: 4;
// functions: 5). Its functions get prototypes in part 3 inside the same
// #if lines (unless the group has a #define or #undef).
//
// Sections: some # lines must stay between the items around them:
// #pragma (not #pragma once; #pragma pack changes the structs after it),
// #undef, #line, and a #define of a name defined before. Each of them
// starts a new section. The 5 parts are sorted inside each section, and
// the sections stay in the order they are written (like C). Only
// prototypes move up further: to the first section where the types in
// their head are known (usually section 0), so a function can still be
// called above where it is written. A file with none of these # lines is
// one section (and the files of a folder module share section 0).
//
// Known limit: a tentative definition of a static array with no size
// (static int a[] = ...;) in a cycle is a C error.
//
// inline functions that are not static: in C a function whose
// declarations all say inline (not static) has no normal copy, so a call
// that isn't inlined (-O0, or &f) doesn't link. So:
//   - one C file (a program): written as static inline (c-like's own
//     rules still decide who can use it);
//   - for a C project (library: clc -emit-c on a module, and the .h):
//     static inline too, and the .h gets a copy; but if it uses a private
//     name of its module, the .h can't see that name: then the .h gets a
//     plain prototype and the module's C code one normal copy (its
//     prototypes leave out "inline").
//
// Writes the files' C code into out. *uses_rotate: set to 1 if any of
// them uses <<< or >>>. library: a module's C code for a C project.
// Returns 0 on error (after printing it).
int emit_files(cl_file_t **files, size_t count, strbuf_t *out,
               int *uses_rotate, int library);

// The lines that must come before every #include of the C output: in
// each file, before its first #include and its code, a #define / #undef
// of a name C reserves for the system (_GNU_SOURCE, _XOPEN_SOURCE,
// _FILE_OFFSET_BITS), or an #if ... #endif group of only such lines. They
// are written to out (and left out of the files' own C code). Call it
// before emit_files.
void emit_prelude(cl_file_t **files, size_t count, strbuf_t *out);

// A .h for plain C code that uses module files[0..count-1] (one module:
// one file, or all files of a folder module): its #include and #define
// lines, an #include "x.h" for each module it imports, all its types
// (C needs them, static ones too), prototypes of its public functions
// (also generic versions it makes), and extern declarations of its
// public variables, then static inline copies of its public inline
// functions (see above). In an include guard (CL_MODULE_BITSET_H) and
// extern "C" { } for C++. No #line lines. The C code itself comes from
// clc -emit-c on the module.
int emit_header(cl_file_t **files, size_t count, strbuf_t *out,
                int *uses_rotate);

// For a module's C code for a C project (clc -emit-c on a module): an
// imported module's declarations only, like its .h (its own C code is
// built separately, so two modules sharing an import can be linked
// together).
int emit_declarations(cl_file_t **files, size_t count, strbuf_t *out,
                      int *uses_rotate);
