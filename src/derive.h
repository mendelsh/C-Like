#pragma once

#include "load.h"
#include "parser.h"
#include "util.h"

// A hash and an equality for any type, written by clc (step 37), for
// std/hash:
//
//     [T] uint64_t of_seed(const T *x, uint64_t seed) {
//         return __clc_hash(x, seed);
//     }
//     [T] bool eq(const T *a, const T *b) { return __clc_eq(a, b); }
//
// In each version of such a generic the call is replaced by C for the
// generic's first type (T): with T = struct point { int x, y; }
//
//     u64((uint64_t)((*x).y), u64((uint64_t)((*x).x), seed))
//     ((*a).x == (*b).x && (*a).y == (*b).y)
//
// Numbers, bool, enums and pointers: their value (u64, float_bits for
// floats; == for eq). char * / const char *: a C string (str, str_eq).
// A struct: field by field (also the fields of a struct in it). An
// array: [E]of_n / [E]eq_n with its size; a slice: its length and
// items. A union, a struct clc can't find, void: an error.
//
// The names it uses must be in the generic's module, as in std/hash:
// u64, float_bits, str, str_eq, and the generics of_n and eq_n.

// Is call node n (in file f) __clc_hash(...), __clc_eq(...) or
// __clc_cmp(a, b, r) (r: an int variable it may use; -1 / 0 / 1, for
// std/sort: numbers by value, strings by bytes, structs field by field,
// arrays and slices item by item, a nested struct through [F]cmp)? 1 /
// 2 / 3, else 0.
int derive_kind(const cl_file_t *f, const node_t *n);

// The C text for call n (derive_kind != 0) in version v of a generic
// (in v->owner), made in file f (the versions it needs are added to
// f). args: the call's two arguments as C text. Returns 0 on
// error (after printing it).
int derive_text(cl_file_t *f, const instance_t *v, const node_t *n,
                char *const *args, strbuf_t *out);
