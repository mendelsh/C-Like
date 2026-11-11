#pragma once

#include <stddef.h>

#include "lexer.h"
#include "load.h"
#include "platform.h"
#include "util.h"

// C types, as far as clc knows them (used by types.c).
//
// Built-in types (int, unsigned long, char *, double, ...) and the
// standard ones (uint64_t, size_t, ...: their meaning comes from the
// platform facts, see platform.h) are known exactly. Structs, unions,
// enums and typedefs are "named": declared in some file at some token.
// Anything else is unknown: clc never guesses.

typedef enum {
    T_UNKNOWN,
    T_VOID, T_BOOL,
    T_CHAR, T_SCHAR, T_UCHAR,
    T_SHORT, T_USHORT, T_INT, T_UINT,
    T_LONG, T_ULONG, T_LLONG, T_ULLONG,
    T_FLOAT, T_DOUBLE, T_LDOUBLE,
    T_NAMED,            // a struct / union / enum / typedef: see file, tok
    T_FUNC,             // a function (as a pointer): name is its C text,
                        // like "void (*)(int)"
} base_t;

typedef struct ctype_t {
    base_t base;
    const cl_file_t *file;  // T_NAMED: the file that declares it
    size_t tok;             // T_NAMED: its typedef name or struct tag token
    int depth;              // how many * (arrays count as *): char *s -> 1
    const char *name;       // how it was written, when that helps:
    size_t name_len;        // "uint64_t", "FILE" (or NULL)
    const struct ctype_t *args;  // a generic struct's types: [int]pair ->
    size_t arg_count;            // tok is pair's name, args = { int }
    int arrays;             // how many of the outer * are arrays (with a
                            // size clc can write: sizeof): int a[3] -> 1
    int is_const;           // const char *: the char is const (only used
                            // for a slice's elements: const char[..])
} ctype_t;

extern const ctype_t UNKNOWN_TYPE;

// Is t a word that makes a built-in type: int, unsigned, char, long, ...
int is_builtin_word(const token_t *t);

// The built-in type written in toks from `first`: unsigned long int,
// const char, long double, ... (qualifiers like const are skipped).
ctype_t builtin_type(const token_t *toks, size_t first, size_t end);

// A standard type name (uint64_t, size_t, ...) with its meaning on this
// platform, or UNKNOWN_TYPE if t is not one (or the platform is unknown).
ctype_t std_type(const token_t *t);

// The standard type t (STD_SIZE_T, ...) on this platform.
ctype_t std_type_of(std_type_t t);

// The type of a literal: 42, 10u, 0xFFFFFFFF, 1.5f, 'a', L"hi", ...
// (C's rules; integers depend on the platform's sizes).
ctype_t literal_type(const token_t *t);

// Can the number in token t (with a - in front if `negative`) be used as
// type b without changing its value? 1 yes, 0 no, -1 can't tell (no
// platform facts). 300 doesn't fit uint8_t, -1 doesn't fit unsigned,
// 2.5 doesn't fit int; any number fits double.
int number_fits(const token_t *t, int negative, base_t b);

// The C spelling of a built-in type: "unsigned long", "_Bool".
const char *base_c_name(base_t b);

// Size in bytes of a built-in type on this platform, 0 if not known.
int base_size(base_t b);

// Is it signed? (only for integer types)
int base_signed(base_t b);

// Writes the type for people: "int", "unsigned long *", "uint64_t",
// "struct point", "bitset.t", "?" (unknown).
void type_text(ctype_t t, strbuf_t *out);
