#pragma once

#include "load.h"

// Rewrites that need to know types: receivers, $ operators, and . on
// pointers.
//
// Receivers: a module function used like a method.
//
//     bitset.t b = 0;
//     b.set(3);        ->  cl_module_bitset_set(&b, 3)
//     p.count();       ->  cl_module_bitset_count(*p)    (p is a bitset.t *)
//
// When a variable's declared type is a module type (bitset.t, or t
// inside bitset.c-l, or t with import bitset as _), x.name(args) calls
// that module's function `name` with x as the first argument.
//
//   - The function's first parameter must have exactly that type
//     (strict), else it's an error.
//   - Pointers adapt: & is added or * is added as needed (only one &).
//   - p->set() is the same as p.set().
//   - Other variables are left alone (o.run() on a normal struct with a
//     function pointer field is plain C).
//   - A struct type with a field named like a module function is an
//     error for that name: b.name would mean two things.
//
// x can be any expression whose type the compiler can work out:
// b.with(1).count(), arr[0].set(1), h.bits.set(2), make().count(), ...
// (see expr_type in receiver.c). & is only added to things that have an
// address: b.with(1).set(3) is an error.
//
// $ operators (same type rules, & or * the same way):
//
//     b $with 3    ->  cl_module_bitset_with(b, 3)     needs 2 parameters
//     $lsb b       ->  cl_module_bitset_lsb(b)         needs 1 parameter
//     b $add 7;    ->  cl_module_bitset_add(&b, 7)     void is fine too
//
// They have the precedence of + and - ($lsb like -b), and their result
// has the function's return type: b $with 1 $with 5, ($lsb b) ... work.
// A $ operator has no plain C meaning, so a left side whose type is not
// a module type is an error.
//
// . on pointers:  p.x -> p->x  when p is a pointer (also through
// typedefs with a *, like typedef node_t *list;). pp.x with pp a pointer
// to a pointer is an error: . goes through one pointer only.
//
// All three need types, so they live together here (types.c).
//
// Runs after module_renames() (it uses f->replace). Returns 0 on error
// (after printing it).
int type_rewrites(cl_file_t *f);

// clc -types: prints every expression of f with its type ("?" when the
// compiler can't tell). Changes nothing.
void print_types(cl_file_t *f);

// For a receiver call x.name(...) with x of type xt (a version's type: a
// module type, or a typedef of one): the C name of the function to call
// (cl_module_alloc_grow), its first parameter's type, and whether it
// gives back its first parameter (return x; see receiver_call). Returns 0
// if there is none, or it is a generic function (not done here).
int receiver_target(const struct type_t *xt, const token_t *name, strbuf_t *cname,
                    const struct type_t **pt, int *gives_back);
