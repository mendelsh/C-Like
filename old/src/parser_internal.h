#pragma once

// Shared by parser.c and expr.c only. Other files use parser.h.

#include "parser.h"

typedef struct {
    const char *path;
    const token_t *toks;

    // Names made with typedef in this file (token indices), so that
    // "point_t p;" and "(point_t)x" are understood. Names from #include
    // files are not known; see looks_like_decl() and is_cast().
    size_t *typedefs;
    size_t typedef_count;
    size_t typedef_cap;

    // More type names, from imported modules ("bitset.t").
    const char *const *extra_types;
    size_t extra_type_count;

    // Generic structs declared so far ([K, V] struct record): their tag
    // tokens. [int, char *]record is a type then.
    size_t *generic_structs;
    size_t generic_struct_count;
    size_t generic_struct_cap;

    // For each typedef: 1 if it is a generic's type name ([T] ..., or
    // #generic T): then T(x); is a call (T given a function), not a
    // declaration of x. (Grows with typedefs.)
    char *param_typedef;
} parser_t;

// --- nodes ---
node_t *new_node(node_kind_t kind, size_t first, size_t last);
void add_kid(node_t *parent, node_t *kid);

// --- errors: "path:line:col: error: ..." ---
void error_at(const parser_t *p, size_t i, const char *msg);
// with the token's text in the middle: before 'text' after
void error_tok(const parser_t *p, size_t i, const char *before,
               const char *after);
// Checks that token i is `text`; prints "expected 'text' before ..." if not.
int expect(const parser_t *p, size_t i, const char *text);

// --- tokens ---
int is_punct(const token_t *t, const char *text);
int is_name(const token_t *t, const char *text);
int is_open(const token_t *t);
int is_close(const token_t *t);

// Index of the token closing the ( [ { at `open`, or NO_TOKEN on error.
size_t match_group(const parser_t *p, size_t open);

// From i, the first token outside any brackets that is stop1 or stop2
// (stop2 may be NULL). Also stops at an unopened closing bracket or the
// end of the file. NO_TOKEN on a bracket error.
size_t find_stop(const parser_t *p, size_t i, const char *stop1,
                 const char *stop2);

// Does a type name start at i? (int, struct, const, a typedef,
// [int, char *]record, ...)
int starts_type(const parser_t *p, size_t i);

// --- parser.c ---
node_t *parse_block(parser_t *p, size_t *pos);
// Is t a type name of the generic being parsed (T, a #generic name)? It
// can also be a value there ([int, 4]: shrink is 4).
int is_param_name(const parser_t *p, const token_t *t);

// --- expr.c ---
// Is the argument at i a block of statements, { x++; }, given to a
// macro? (A { } with a ; anywhere in it; { 1, 2 } is a list.)
int block_arg(const parser_t *p, size_t i);
// Parse the tokens first..last as one expression (commas allowed).
node_t *parse_expr_range(parser_t *p, size_t first, size_t last);
// Same, for the value after = in a declaration: { ... } or an
// expression without top-level commas.
node_t *parse_init_range(parser_t *p, size_t first, size_t last);
// Parse first..last as one call, f(...), and nothing after it (a macro's
// statement with no ; after it).
node_t *parse_call_only(parser_t *p, size_t first, size_t last);
