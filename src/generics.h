#pragma once

#include "load.h"

// Generic functions and structs:
//
//     [T] T max(T a, T b) { return a > b ? a : b; }
//     ... [int]max(x, y) ...
//     [K, V] struct record { K key; V value; };
//     [int, char *]record r;      (a type, anywhere a type can be)
//
// Each version used ([int]max, [unsigned long]max, ...) becomes its own
// C copy of the function, with T replaced: max__int, max__unsigned_long.
// A struct version becomes its own struct (with a typedef):
// record__int__char_p.
// The generic itself is not written to C (it isn't C). A copy is written
// right before the top-level item that first uses it (emit.c), so types
// it is used with are already declared there.
//
// This step finds the versions and checks them:
//   - [int]nope(...)          nope is not a generic function
//   - [int, long]max(...)     max takes 1 type
//   - &max                    max is generic: write which version
//   - [int]max inside a generic: not supported yet
//
// The use [int]max is rewritten to max__int (f->replace). A plain call
// max(a, b) is left for types.c, which works out T from the arguments.
// Returns 0 on error (after printing it).
int generic_versions(cl_file_t *f);

// The generic function named like token t in f, or NULL.
const node_t *find_generic(const cl_file_t *f, const token_t *t);

// The name token of generic def: the function's name, or the struct's
// (record in [K, V] struct record { ... }).
size_t generic_name_token(const cl_file_t *f, const node_t *def);

// The version of generic def with these C types ("int", "char *"), first
// used in top-level item `item`: added to f->instances if new. Returns
// its C name (max__int), owned by f.
const char *generic_version(cl_file_t *f, const node_t *def,
                            char *const *types, size_t item);
