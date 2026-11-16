#pragma once

#include <stddef.h>

#include "ctypes.h"
#include "load.h"
#include "typetree.h"

// What the names in a type tree mean, and what follows from that.
//
// A type is a tree (typetree.h): a const type_t *, NULL when clc can't
// tell. The reader makes a tree from a declaration's tokens;
// type_resolve() here fills in what its names mean: a struct / union /
// enum / typedef is declared in def_file, named by token def_tok there
// (a typedef's name, or a struct tag right before its { body }).
// The readers here (type_written, type_read_decl, ...) do both.
//
// Used by types.c (the types of expressions), generics.c (versions) and
// emit.c (declarations written from their trees).

// The most type names a generic can have ([A, B, ...]).
#define MAX_TYPE_PARAMS 16

// Token i's module C name (cl_module_...) if module renames gave it one,
// else NULL. (Other rewrites, like [point]pair -> pair__point, are not
// module names.)
const char *module_c_name(const cl_file_t *f, size_t i);

// Is c the C name "cl_module_<module>_<name>"?
int is_c_name(const char *c, const char *module, const token_t *name);

// The files whose top-level names can be seen from f: f itself, the
// other files of its module (a folder module), the modules it imports
// (all their files), and its "..." C headers. seen_file(f, k) for k in
// 0 .. seen_count(f) - 1. (A header clc couldn't read has tree NULL.)
size_t seen_count(const cl_file_t *f);

const cl_file_t *seen_file(const cl_file_t *f, size_t k);

// Is g one of the files where f's plain names (no module prefix) are
// declared: f itself or one of its C headers?
int plain_names_in(const cl_file_t *f, const cl_file_t *g);

// The definition of  struct / union / enum tag { ... }  seen from f: sets *file and
// *tag (the tag token in the definition). Returns 0 if not found.
int find_tag(const cl_file_t *f, const token_t *tag,
             const cl_file_t **file, size_t *tok);

// The top-level typedef in g whose name has the text of t, or NO_TOKEN.
size_t find_typedef(const cl_file_t *g, const token_t *t);

// The top-level declaration in g that declares token tok, or NULL.
const node_t *decl_of(const cl_file_t *g, size_t tok);

// The generic ([T] ...) in g whose definition holds token tok, or NULL.
const node_t *generic_def_of(const cl_file_t *g, size_t tok);

// Is t not known: NULL, typeof(x), a struct clc can't find (also a
// pointer to one, a slice of one)? FILE is known, by its name.
int type_unknown(const type_t *t);

// Fills in what the names in tree t mean (def_file, def_tok).
void type_resolve(type_t *t);

// A type written without a name (toks[first .. end-1]): int, char *,
// [int]pair, int[..], void (*)(int). NULL if clc can't read it.
const type_t *type_written(const cl_file_t *f, size_t first, size_t end);

// The declaration in tokens first .. end - 1 of f: a tree for each name.
// Returns 0 if clc can't read it. (ty_decl_free when done.)
int type_read_decl(const cl_file_t *f, size_t first, size_t end, ty_decl_t *d);

// The type of the name at token `name`, declared in tokens
// first .. end - 1 of f. NULL if clc can't read the declaration.
const type_t *type_of_name(const cl_file_t *f, size_t first, size_t end,
                        size_t name);

// The same for a top-level item (a function: its head, up to the {).
const type_t *type_of_item(const cl_file_t *g, const node_t *item,
                        size_t name);

// Is t a typedef's name (not a struct / union / enum)?
int type_is_typedef_name(const type_t *t);

// What typedef name t is, one step: typedef node_t *list;  -> node_t *.
// NULL if clc can't read the typedef.
const type_t *type_typedef(const type_t *t);

// What a typedef really is: u64 -> unsigned long, bitset.t -> uint64_t,
// list -> node_t *. A struct / union / enum stays as it is.
const type_t *type_real(const type_t *t);

int type_is_pointer_like(const type_t *t);

// Is t a pointer to a function, written out: void (*)(int)? (Like a
// function's name it counts as a value, not as a pointer.)
int type_is_function_pointer(const type_t *t);

// What t points to (or its elements: int a[3]), through typedefs: *p,
// p[0]. NULL if t is not a pointer.
const type_t *type_pointee(const type_t *t);

// How many * deep t is (arrays count, and a typedef's *): char *s -> 1.
int type_depth(const type_t *t);

// The type under t's * (no typedef steps): bitset.t ** -> bitset.t.
const type_t *type_under(const type_t *t);

// As a value an array is a pointer to its first element, and a function
// a pointer to it (also as parameters: int a[], int f(int)).
const type_t *type_decay(const type_t *t);

// Is t an array (int a[3]; not a pointer)?
int type_is_array(const type_t *t);

// Slices: elem[..]. Its element type, or NULL if t is not a slice.
const type_t *type_slice_elem(const type_t *t);

int type_is_slice(const type_t *t);

const type_t *type_slice(const type_t *elem);

// t without const and volatile, on any level (a generic's T is never
// const).
const type_t *type_without_const(const type_t *t);

// A type from ctypes.c (a literal's, a standard type) as a tree.
const type_t *type_from_ctype(ctype_t c);

const token_t *type_name_token(const type_t *t);

// Are a and b the same type? With c_types as C sees it: size_t and
// unsigned long are one type (a typedef only gives it another name);
// without, they must be written with the same names. const is not
// looked at.
int type_same(const type_t *a, const type_t *b, int c_types);

int type_same_c(const type_t *a, const type_t *b);

// Are a and b the same struct / union / enum / typedef, under their *?
int type_same_named(const type_t *a, const type_t *b);

// Is t one of its module's types (then x.name() looks in that module)?
int type_is_module_type(const type_t *t);

// The { body } of struct type t (through typedefs): sets *file, *open,
// *close.
int type_struct_body(const type_t *t, const cl_file_t **file, size_t *open,
                size_t *close);

// Which of def's type names t is (T, written alone), or -1.
int type_param_index(const cl_file_t *g, const node_t *def, const type_t *t);

// Does t use one of def's type names (T, T *, [T]pair, T[..])?
int type_uses_param(const cl_file_t *g, const node_t *def, const type_t *t);

// t with def's type names replaced by args: T -> int, T * -> int *,
// [T]pair -> [int]pair, T[..] -> int[..]. NULL if a type it needs is
// not known.
const type_t *type_substitute(const cl_file_t *g, const node_t *def,
                         const type_t *const *args, const type_t *t);

// Is t a struct with no fields (struct heap {};), through typedefs? Such
// a type holds nothing: it is not written to C (C has no empty struct),
// and it is only used through pointers.
int type_is_empty(const type_t *t);

// Does a field of type t take no room: an empty struct, or a pointer to
// one (heap *alloc)? Such a field is left out of its struct in C: reading
// it gives NULL, writing it does nothing.
int type_takes_no_room(const type_t *t);

// The type of field `field` of struct type t (NULL if none). For a
// generic struct ([int]pair) its type names become its types.
const type_t *type_field(const type_t *t, const token_t *field);

// Does struct type t have a field with the text of `field`?
int type_has_field(const type_t *t, const token_t *field);

// Writes t for people: "int", "unsigned long *", "uint64_t",
// "struct point", "bitset.t", "int[..]", "[int]pair", "int (*)[3]",
// "?" (not known). An array is shown as the pointer it is as a value.
void type_text(const type_t *t, strbuf_t *out);

// How type t is written in C, for a generic's version: "int", "char *",
// "const char *", "uint64_t", "struct point", "cl_module_bitset_t",
// "pair__int", "int[3]".
void type_c_spelling(const type_t *t, strbuf_t *out);

// One parameter (tokens first .. end - 1 of g), as it is inside the
// function: int a[] is a pointer.
const type_t *type_read_param(const cl_file_t *g, size_t first, size_t end);
