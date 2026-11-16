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
// C copy of the function, with T as its type: max__int,
// max__unsigned_long.
// A struct version becomes its own struct (with a typedef):
// record__int__char_p.
// The generic itself is not written to C (it isn't C). A copy is written
// right before the top-level item that first uses it (emit.c), so types
// it is used with are already declared there.
//
// This step reads every declaration, type and [int]max of f as a type
// tree (typetree.h, typeinfo.h) and checks it:
//   - [int]nope(...)          nope is not a generic function
//   - [int, long]max(...)     max takes 1 type
//   - &max                    max is generic: write which version
//   - int[..] s               write int s[..]
// A node with c-like types (a slice, a generic struct, a generic's T) is
// marked NODE_CLIKE: emit.c writes it from its trees. The versions those
// types need are made here: [int]pair, int[..], [int]max.
//
// Generics can use generics: [T] T first([T]pair *p), max(max(a, b), c)
// inside [T] T max3(...). Those are in terms of T, so their versions are
// made for each version of the outer generic (generic_expand): its
// marked nodes again with T as its type, and the calls types.c found
// (generic_inner_use).
//
// A plain call max(a, b) is left for types.c, which works out T from the
// arguments. Returns 0 on error (after printing it).
int generic_versions(cl_file_t *f);

// The generic named by token tok of f (a function if want_struct is 0,
// a struct if 1): max in f, list.push / list.t from module list, or push
// from a module imported "as _". Sets *owner to the file with its text.
// NULL if there is none.
const node_t *generic_lookup(const cl_file_t *f, size_t tok, int want_struct,
                             const cl_file_t **owner);

// The generic named like token t in g's module (g, or any file of a
// folder module; want_struct as above), or NULL. Sets *owner to the file
// that has it.
const node_t *generic_in(const cl_file_t *g, const token_t *t, int want_struct,
                         const cl_file_t **owner);

// Adds one token's text (s, n chars) to a type's C text, with the
// spaces clc always writes: "void (*)(int)", "const char *". The same
// type written two ways gets the same text (and so the same version).
void type_text_add(strbuf_t *b, const char *s, size_t n);

// The C name of generic def's version with these C types: max__int,
// pair__char_p; in a module cl_module_list_push__int. (owner: the file
// with def.) New memory.
char *generic_version_name(const cl_file_t *owner, const node_t *def,
                           char *const *types);

// The same, from its types as trees.
char *generic_version_name_of(const cl_file_t *owner, const node_t *def,
                              const struct type_t *const *args);

// Generic def (in file owner) given only its first `given` types: fills
// in the rest from their defaults (#generic K, Hash = [K]hash.of), each
// with the types before it put in. Returns 0 if one has no default.
int generic_defaults(const cl_file_t *owner, const node_t *def,
                     const struct type_t **types, size_t given);

// Can generic def be given n types in [ ] (all, or the ones before its
// defaults)?
int generic_count_ok(const node_t *def, size_t n);

// The types given to generic def (in file owner), written in file f:
// args[0 .. count - 1], names[k] the name token arg k was given with
// ([int, shrink = 4]) or NO_TOKEN (names may be NULL: none). Puts each in
// its place in types[0 .. def->name_count - 1] and fills the others from
// their defaults. Returns 0 if they don't fit (too many, a name def
// doesn't have, one given twice, one missing with no default); then, if
// why is not NULL, it gets what is wrong ("it has no type name size").
int generic_place_args(const cl_file_t *f, struct type_t *const *args,
                       const size_t *names, size_t count, const cl_file_t *owner,
                       const node_t *def, const struct type_t **types,
                       strbuf_t *why);

// The same for [ ... ]name written as an instance node (its kids: one
// per type, "shrink = 4" too): [int, shrink = 4]list.make.
int generic_instance_args(const cl_file_t *f, const node_t *inst,
                          const cl_file_t *owner, const node_t *def,
                          const struct type_t **types, strbuf_t *why);

// Is generic def (in file f) a typedef: [T] typedef T *ptr_to;?
int generic_is_typedef(const cl_file_t *f, const node_t *def);

// The name token of generic def: the function's name, or the struct's
// (record in [K, V] struct record { ... }).
size_t generic_name_token(const cl_file_t *f, const node_t *def);

// The version of generic def (in file owner) with these types (trees:
// int, char *), first used in top-level item `item` of f: added to
// f->instances if new (and the versions its types need: [[int]pair]pair
// needs [int]pair). Returns its C name (max__int), owned by f.
const char *generic_version(cl_file_t *f, const cl_file_t *owner,
                            const node_t *def,
                            const struct type_t *const *args, size_t item);

// Records a call of generic `target` inside generic `outer`'s body, with
// types in terms of outer's type names (trees: T, T *, int). In each
// version's copy token tok is the version's name; with `open` (or NULL):
// the name, open, then the token's own text.
// A receiver call inside generic `outer` on a value of type xt (a T or
// T *): resolved for each version (see inner_recv_t).
void generic_inner_recv(cl_file_t *f, const node_t *outer, const node_t *call,
                        const struct type_t *xt);

// The last generic_inner_use gets `lead` written before the version's
// name: l = push__int(l, ...).
void generic_inner_lead(cl_file_t *f, const char *lead);

void generic_inner_use(cl_file_t *f, const node_t *outer, size_t tok,
                       const cl_file_t *owner, const node_t *target,
                       const struct type_t *const *types, size_t count,
                       const char *open);

// For every version (also the ones this makes): makes the versions its
// body needs, with T replaced ([T]pair in first__int -> pair__int), and
// the rewrites for its copy. Struct versions are ordered so a struct
// comes before the structs that contain it. Returns 0 on error.
int generic_expand(cl_file_t *f);

// A text with types in it: CL_TYPE_MARK and a letter ('a' + k) where
// types[k] goes. Returns its C text (new memory), each type as C writes
// it: int, void (*)(int), slice__int.
char *generic_text(const char *text, const struct type_t *const *types,
                   size_t count);

// Records such a text inside generic `outer`'s body, its types in terms
// of outer's type names: each version's copy gets it before (or after)
// token tok's text, with its own types.
void generic_inner_text(cl_file_t *f, const node_t *outer, size_t tok, int after,
                        const char *text, const struct type_t *const *types,
                        size_t count);

// Slices: the generic named `name` in clc's slice code (cl_slices):
// "slice" (the struct), "slice_of", "slice_part", "slice_at".
const node_t *slice_generic(const char *name);

// The C name of type elem's slice (elem[..]): slice__int. New memory.
char *slice_version_name(const char *elem);
