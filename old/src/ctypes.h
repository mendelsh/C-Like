#pragma once

#include <stddef.h>

#include "lexer.h"
#include "load.h"
#include "platform.h"
#include "util.h"

// C's built-in types, as far as clc knows them (types.c makes its type
// trees, typetree.h, from these).
//
// Built-in types (int, unsigned long, double, ...) and the standard ones
// (uint64_t, size_t, ...: their meaning comes from the platform facts,
// see platform.h) are known exactly.

typedef enum {
    T_UNKNOWN,
    T_VOID, T_BOOL,
    T_CHAR, T_SCHAR, T_UCHAR,
    T_SHORT, T_USHORT, T_INT, T_UINT,
    T_LONG, T_ULONG, T_LLONG, T_ULLONG,
    T_FLOAT, T_DOUBLE, T_LDOUBLE,
    T_NAMED,            // a struct / union / enum / typedef (in a type
                        // tree: see type_t.def_file)
} base_t;

// A built-in or standard type, or a literal's type.
typedef struct ctype_t {
    base_t base;
    const char *name;       // a standard type's name: "uint64_t" (or NULL)
    int depth;              // 1 for a string: "hi" is an array of char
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

// Its name for people: "unsigned long", "bool", "?" (unknown).
const char *base_text(base_t b);

// Size in bytes of a built-in type on this platform, 0 if not known.
int base_size(base_t b);

// Is it signed? (only for integer types)
int base_signed(base_t b);
