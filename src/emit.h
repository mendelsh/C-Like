#pragma once

#include <stddef.h>

#include "lexer.h"
#include "load.h"
#include "parser.h"
#include "util.h"

// Writes the C code for the file into out.
//
// Most tokens are copied as-is, together with the text between them
// (spaces, comments, line endings), so the output looks like the input:
// same layout, same comments, same line numbers.
//
// Nodes that need other C code are rewritten. Below, "cl_" is really
// "cl_<number>_" (see names.h), so the names can't collide with yours:
//     a <<< n   ->  cl_rotl(a, n)        a >>> n   ->  cl_rotr(a, n)
//     a <<<= n  ->  cl_rotl_set(&(a), n) a >>>= n  ->  cl_rotr_set(&(a), n)
// and where C needs a constant (file level, static variables, case):
//     a <<< n   ->  cl_rotl_const(a, n)  a >>> n   ->  cl_rotr_const(a, n)
// The helpers are written at the top of the output, only if used.
//
//     defer stmt;   the statement is copied to every place where its
//                   { } block is left (see defer.c)
//
//     #import x     kept only as a comment: /* #import x */  (load.c puts
//                   x.c-l's code before this file)
//
//     #module x     also kept as a comment
//
//     [T] T max(...)   left out; each version used ([int]max) is written
//                      as its own copy max__int (see generics.h)
//
// The top-level items are written in the order of order.h (types, then
// prototypes, then variables, then functions); emit_files is there.
//
// f->replace: per token, a text written instead of it (module names,
// receivers, ...), or NULL for none.
//
// If a file uses <<< or >>>, emit_helpers must be written once, before
// all files.

// The helpers for <<< and >>>.
void emit_helpers(strbuf_t *out);
