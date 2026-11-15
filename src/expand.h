#pragma once

#include "load.h"

// Macros are expanded by clc (step 35), so c-like works inside them:
//
//     #macro EACH(list, i, code)
//         for (size_t i = 0; i < list.count; i++) {
//             code
//         }
//     #endmacro
//
//     EACH(l, k, { sum += l.items[k]; })      // l can be a pointer here
//
// A macro's use is replaced by its body, with the arguments put in, the
// way the C compiler does it (#, ##, __VA_ARGS__, a macro inside a macro,
// a macro that is not expanded inside itself), and only then the file is
// parsed: so the code a macro makes is c-like code like any other.
//
// Which macros: one that the files of a module (or the program's file)
// define once, at the top level, with #define or #macro. Its uses in
// those files are expanded. Its #define line stays in the C output (for
// #if lines, and for plain C code that uses the module).
//
// Everything else is left to the C compiler, as before (so the macro's
// body has to be plain C there):
//   - a macro from a C header, or one that a "..." header of the file
//     also defines or undefines
//   - a macro defined inside #if ... #endif, inside a function, more than
//     once, or with an #undef
//   - a macro that names itself in its body (also through other macros)
//   - a macro with __VA_OPT__, or one clc's lexer can't read
//   - a use clc can't expand: wrong number of arguments, a # line in the
//     arguments, a ## that makes no token (the C compiler says why)
//   - a module's macro used from another file (list.MAX, list.EACH(...))
//
// One thing is more than C: a , inside { } doesn't split a macro's
// arguments if the macro would get too many otherwise, so a block given
// to a macro can have commas: EACH(l, k, { int a = 1, b = 2; ... }).
//
// And one is different: a C macro from a system header that uses # or ##
// on its arguments sees them expanded: assert(n < MAX) says n < 64. (For
// such a macro from a "..." header, clc knows its body and leaves its
// arguments as they are.)
//
// Lines stay in place: the text of a file after expansion has the same
// number of lines, a macro's code is on the line of its use, and a
// multi-line argument keeps its lines. So C errors point at the right
// line. A token made by a macro has the place of the macro's use and
// knows the macro (token_t.macro), for "note: this code comes from ...".
//
// Call it for the files of one group (see load_group) after their
// imports are loaded and their module names are merged, before parsing.
// It replaces the text and tokens of the files that use such macros.
// Returns 0 on error (after printing it).
int expand_macros(cl_file_t **files, size_t n);
