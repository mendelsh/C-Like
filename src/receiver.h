#pragma once

#include "load.h"

// Receivers: a module function used like a method.
//
//     bitset.t b = 0;
//     b.set(3);        ->  cl_module_bitset_set(&b, 3)
//     p.count();       ->  cl_module_bitset_count(*p)    (p is a bitset.t *)
//
// When a variable's declared type is a module type (bitset.t, or t
// inside bitset.cl, or t with import bitset as _), x.name(args) calls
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
// Runs after module_renames() (it uses f->replace). Returns 0 on error
// (after printing it).
int receiver_calls(cl_file_t *f);
