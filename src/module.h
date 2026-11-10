#pragma once

#include <stddef.h>

#include "lexer.h"
#include "load.h"

// Modules (see plan.c-l). bitset.c-l starts with  #module bitset
//
//   In bitset.c-l: every top-level function, global, typedef, struct /
//   union / enum name and enum constant gets the C name
//   cl_module_bitset_<name>, and its uses in the file are renamed too —
//   except where a local variable or parameter with the same name hides
//   it, struct field names (p.set, struct { int set; }) and labels.
//
//   In a file with  #import bitset  bitset.set and bitset.t (no spaces)
//   become one name token, written as cl_module_bitset_set.
//     #import bitset as bs   bs.set instead (bitset.set is not known here)
//     #import bitset as _    set and t with no prefix; a local name with
//                            the same name hides them, like above
//
// Not renamed yet: a struct defined inside another struct, and names
// inside #define.

// One import line: #import name  or  #import name as alias, where name
// can be a path: #import net/http
typedef struct {
    size_t name;    // token index of the module name (the path's last part)
    size_t alias;   // token index of the alias, or NO_TOKEN
    size_t first;   // the path's first token (= name if no /)
} import_line_t;

// Finds the import lines at the top level of the tokens (before parsing,
// so imports can be loaded first). Adds them to *out (an array of
// *count, grown with realloc).
void find_imports(const token_list_t *tokens, import_line_t **out,
                  size_t *count);

// Adds the loaded file m (from import line `line`) to f's imports.
// Checks: 'as' only for modules, no prefix used twice, no name in two
// "as _" modules. Returns 0 on error (after printing it).
int add_import(cl_file_t *f, cl_file_t *m, import_line_t line);

// Turns  bs . set  (no spaces, bs the prefix of an imported module) into
// one name token "bs.set". Returns 0 on error (unknown name in module).
int merge_module_names(cl_file_t *f);

// The type names f knows from its imports: "bitset.t" (or just "t" for
// import ... as _). Adds new strings to *out (free them with free()).
void import_type_names(const cl_file_t *f, char ***out, size_t *count);

// After parsing: a top-level name of f can't also come from an
// "import ... as _" module. Returns 0 on error.
int check_open_imports(const cl_file_t *f);

// After parsing: if f starts with "#module x", remembers x and the
// top-level names (f->module, f->top). Checks that x matches the file
// name. Returns 0 on error.
int read_module_line(cl_file_t *f);


// Is the top-level name t of module m private (static, or inside
// static { })? Then only m itself can use it.
int module_is_private(const cl_file_t *m, const token_t *t);

// Fills f->replace: the C names for module names (see the top).
// Returns 0 on error (a module macro whose name meets a local, see
// module.c).
int module_renames(cl_file_t *f);
