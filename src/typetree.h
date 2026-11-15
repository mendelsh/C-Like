#pragma once

#include <stddef.h>

#include "ctypes.h"
#include "load.h"
#include "parser.h"
#include "util.h"

// A type as a tree, like a C compiler has it:
//
//     int *(*f[3])(char)      array [3] of
//                               pointer to
//                                 function (char) returning
//                                   pointer to
//                                     int
//
// C's own types and c-like's (slices, generic structs, T) are all kinds
// of the same tree, so no feature needs its own way to read a type.
//
// Three parts (typetree.c):
//   - the tree (type_t);
//   - the reader: a declaration's tokens -> a tree for each name, read
//     like C reads a declarator (from the name outwards);
//   - the printer: a tree and a name -> C (int (*p)[3]), or the way it
//     was written.
//
// A tree made by the reader knows its tokens (file, first, end), so it
// can be printed back exactly as written. Trees are never freed: clc
// runs once and ends, and they are small.

typedef enum {
    TY_BASE,      // int, unsigned long, struct point, a type's name
                  // (size_t, point, bitset.t)
    TY_POINTER,   // elem *
    TY_ARRAY,     // elem[3], elem[]
    TY_FUNC,      // elem(params): elem is what it returns
    TY_SLICE,     // elem[..]
    TY_GENERIC,   // [int, char *]record: a generic struct with its types
    TY_PARAM,     // T inside a generic
    TY_VALUE,     // a number (or constant expression) given in [ ]:
                  // [int, 4]list.List (its tokens: first .. end - 1)
} type_kind_t;

// const and friends: each level of the tree has its own
// (const char *const p: the char and the pointer).
enum {
    TQ_CONST = 1,
    TQ_VOLATILE = 2,
    TQ_RESTRICT = 4,
    TQ_ATOMIC = 8,
};

typedef enum { TAG_NONE, TAG_STRUCT, TAG_UNION, TAG_ENUM } tag_kind_t;

typedef struct type_t type_t;

// One declared name with its type: a variable, a function, a field, a
// parameter.
typedef struct {
    type_t *type;
    size_t name;       // its name token, or NO_TOKEN (int : 3;  f(int))
    size_t first;      // its declarator's tokens: *b[3], (*f)(char)
    size_t end;        // (up to end - 1); after it comes its tail
    size_t tail_end;   // (= 1, : 3, __attribute__((unused))) up to here
    size_t value;      // the = in the tail, or NO_TOKEN
} ty_name_t;

struct type_t {
    type_kind_t kind;
    unsigned quals;          // TQ_...
    type_t *elem;            // POINTER, ARRAY, SLICE: of what;
                             // FUNC: what it returns
    const cl_file_t *file;   // the file with its tokens (NULL: a type
                             // that was made, not read)
    size_t first, end;       // its tokens (first .. end - 1):
                             //   BASE, GENERIC, PARAM: the words before
                             //     the name (static const char)
                             //   POINTER: the * and its const
                             //   ARRAY, SLICE: [ ... ]
                             //   FUNC: ( ... )
    int parens;              // ( ) written around what is inside it:
                             // int (x) -> 1 on the int
    int prefix;              // written before the name, with the base:
                             // int[..] f(void)

    // BASE
    base_t base;             // T_INT, ...; T_NAMED: a name or a tag (see
                             // name); T_UNKNOWN: typeof(x), ...
    tag_kind_t tag;          // struct / union / enum
    size_t name;             // BASE: the type's name or tag token (or
                             // NO_TOKEN: struct { ... }); GENERIC: the
                             // struct's name; PARAM: the T
    size_t body;             // the { of a struct / union / enum body,
                             // or NO_TOKEN

    // GENERIC
    type_t **args;           // its types: int, char *
    size_t *arg_names;       // for each: the name it was given with
                             // ([int, shrink = 4]: shrink's token), or
                             // NO_TOKEN; NULL if none has one
    size_t arg_count;
    size_t open;             // the [ before them

    // PARAM
    size_t index;            // which of the generic's type names

    // FUNC
    ty_name_t *params;
    size_t param_count;
    int variadic;            // ends with ...
    int void_params;         // written (void)

    // What the names mean (filled in by types.c, not by the reader):
    // BASE: the struct / union / enum or typedef it names; GENERIC: its
    // generic struct; PARAM (the reader does this one): its generic.
    const cl_file_t *def_file;  // the file that declares it (NULL: none)
    size_t def_tok;          // its typedef name or tag token there (a
                             // struct with no tag: NO_TOKEN); PARAM: the
                             // T in the generic's [ ]
    const char *text;        // a made BASE's name: "size_t" (or NULL)
};

// --- making types (not read from a file) ---

type_t *ty_base(base_t b);                        // int
type_t *ty_named(base_t b, const char *name);     // size_t (name is kept)
type_t *ty_pointer(const type_t *elem);           // elem *
type_t *ty_array(const type_t *elem);             // elem[]
type_t *ty_slice(const type_t *elem);             // elem[..]
type_t *ty_copy(const type_t *t);                 // to change one node

// What comes before the type in a declaration.
enum {
    TS_TYPEDEF = 1,
    TS_EXTERN = 2,
    TS_STATIC = 4,
    TS_INLINE = 8,
    TS_OTHER = 16,           // register, _Thread_local, _Noreturn, ...
};

// A declaration: static const char *names[3], n = 2;
typedef struct {
    const cl_file_t *file;
    size_t first, end;       // its tokens (with the ; if it has one)
    unsigned storage;        // TS_...
    type_t *base;            // the words before the first name (static
                             // const char)
    ty_name_t *names;        // each name with its tree
    size_t count;
    size_t cap;
} ty_decl_t;

// --- the reader ---

// Reads the declaration in tokens first .. end - 1 of f: up to its ; or,
// for a function with a body, up to the {. generic: the generic it is
// in (its type names, like T, are types), or NULL.
// Returns 0 if clc can't read it (nothing is printed).
int ty_read_decl(const cl_file_t *f, const node_t *generic, size_t first,
                 size_t end, ty_decl_t *out);

void ty_decl_free(ty_decl_t *d);

// A type written without a name (a cast, sizeof, a type in [ ]): tokens
// first .. end - 1. NULL if clc can't read it.
type_t *ty_read_type(const cl_file_t *f, const node_t *generic, size_t first,
                     size_t end);

// One parameter (int a, char *names[], int (*cmp)(int), int = with or
// without a name): tokens first .. end - 1. Returns 0 if clc can't
// read it.
int ty_read_param(const cl_file_t *f, const node_t *generic, size_t first,
                  size_t end, ty_name_t *out);

// The declarations in a struct / union body, one per call: start with
// *pos = the { + 1. Sets *first / *end (like ty_read_decl takes them)
// and moves *pos on. Returns 0 at the }.
int ty_next_field(const cl_file_t *f, size_t *pos, size_t *first, size_t *end);

// --- values in [ ] ---

// Can token t start a value in [ ] (a number, -1, (1 << 4))? (A name
// is read as a type; a constant's name works as a value too.)
int ty_value_start(const token_t *t);

// A value's tree: tokens first .. end - 1 of f.
type_t *ty_value(const cl_file_t *f, size_t first, size_t end);

// A value's text (c_names: with module names as C writes them).
void ty_value_text(const type_t *t, int c_names, strbuf_t *b);

// --- the printer ---

enum {
    TY_C = 1,       // as C: slices and generic structs are their version
                    // names (slice__int, pair__int), module names their
                    // C names; without it: as written (int[..], [int]pair)
    TY_FULL = 2,    // everything that was written: static, attributes,
                    // parameter names and default values. Without it only
                    // the type: const char *, int (*)(const char *, ...)
    TY_MEANT = 4,   // names by what they mean (types.c filled that in),
                    // not as written: point p is "struct point", t is
                    // "bitset.t", long unsigned is "unsigned long"; with
                    // TY_C: point, cl_module_bitset_t. No const. Function
                    // types stay as written (their C text).
    TY_QUALS = 8,   // with TY_MEANT: const and volatile are written, on
                    // every level (a version's types: const char *)
    TY_EMIT = 16,   // the C declaration that goes into the C output, for
                    // a tree whose names are filled in: names by what
                    // they mean, const kept, parameters with their names
                    // (no default values), slices and generic structs as
                    // their versions. An array's size is copied from its
                    // tokens (see ty_set_writer).
};

// Writing C to emit (TY_EMIT), the printer copies some tokens: an
// array's size. While a writer is set, it writes them (emit.c: with the
// rewrites inside them). It returns 0 for tokens it leaves to the
// printer.
typedef int ty_writer_fn(void *ctx, const cl_file_t *f, size_t first,
                         size_t end, strbuf_t *out);
void ty_set_writer(ty_writer_fn *fn, void *ctx);

// Writes type t with a name (or NULL for none): int (*name)[3].
void ty_print(const type_t *t, const char *name, int flags, strbuf_t *out);

// The same in two parts: the words before the declarator ("int"), and
// the declarator ("(*name)[3]"). int a, *b; is one leaf, two
// declarators.
void ty_print_parts(const type_t *t, const char *name, int flags,
                    strbuf_t *leaf, strbuf_t *declarator);

// The words of a declaration that are not its type: static, typedef,
// inline (not if no_inline), attributes. base: the declaration's
// (ty_decl_t.base).
void ty_storage_words(const type_t *base, int no_inline, strbuf_t *out);

// Writes a whole declaration as it was written: static int a = 1, *b;
void ty_print_decl(const ty_decl_t *d, strbuf_t *out);

// The tree in words: "array [3] of pointer to function (char) returning
// pointer to int".
void ty_describe(const type_t *t, strbuf_t *out);

// Does t have a c-like type in it: a slice, a generic struct, or a
// generic's type name (T)?
int ty_is_clike(const type_t *t);

// --- clc -decls (decls.c) ---

// Prints every declared name of f with its tree in words (if show), and
// checks that each declaration and type, printed back from its tree, is
// what was written. Returns 0 if one is not (after printing it).
int print_decls(const cl_file_t *f, int show);
