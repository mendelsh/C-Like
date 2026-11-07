#pragma once

#include <stddef.h>

#include "lexer.h"
#include "load.h"

// Modules (see plan.cl). bitset.cl starts with  module bitset;
//
//   In bitset.cl: every top-level function, global and typedef gets the
//   C name cl_module_bitset_<name>, and its uses in the file are renamed
//   too — except where a local variable or parameter with the same name
//   hides it, struct field names (p.set, struct { int set; }), struct
//   tags and labels.
//
//   In a file with  import bitset;  bitset.set and bitset.t (no spaces)
//   become one name token, written as cl_module_bitset_set.
//
// Not renamed yet: struct / union / enum tags, enum constants, and names
// inside #define.

// Finds the "import name;" lines at the top level of the tokens (before
// parsing, so imports can be loaded first). Adds the name token indices
// to *out (an array of *count, grown with realloc).
void find_imports(const token_list_t *tokens, size_t **out, size_t *count);

// Turns  bitset . set  (no spaces, bitset one of the modules) into one
// name token "bitset.set". Returns 0 on error (unknown name in module).
int merge_module_names(cl_file_t *f, cl_file_t *const *modules,
                       size_t module_count);

// After parsing: if f starts with "module x;", remembers x and the
// top-level names (f->module, f->top). Checks that x matches the file
// name. Returns 0 on error.
int read_module_line(cl_file_t *f);

// The type names other files see from module m: "bitset.t", ...
// Adds new strings to *out (free them with free()).
void module_type_names(const cl_file_t *m, char ***out, size_t *count);

// Fills f->replace: the C names for module names (see the top).
void module_renames(cl_file_t *f);
