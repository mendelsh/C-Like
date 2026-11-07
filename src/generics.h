#pragma once

#include "load.h"

// Generic functions:
//
//     [T] T max(T a, T b) { return a > b ? a : b; }
//     ... [int]max(x, y) ...
//
// Each version used ([int]max, [unsigned long]max, ...) becomes its own
// C copy of the function, with T replaced: max__int, max__unsigned_long.
// The generic itself is not written to C (it isn't C). A copy is written
// right before the top-level item that first uses it (emit.c), so types
// it is used with are already declared there.
//
// This step finds the versions and checks them:
//   - [int]nope(...)          nope is not a generic function
//   - [int, long]max(...)     max takes 1 type
//   - max(a, b)               max is generic: write [int]max (working out
//                             the type by itself comes later)
//   - [int]max inside a generic: not supported yet
//
// The use [int]max is rewritten to max__int (f->replace). Returns 0 on
// error (after printing it).
int generic_versions(cl_file_t *f);
