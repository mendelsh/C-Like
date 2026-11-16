#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>

#line 1 "src/parser.c-l"
// Functions, declarations and statements. Expressions are in expr.c.

#include "parser_internal.h"
#line 4 "src/parser.c-l"
#include "util.h"
#line 6 "src/parser.c-l"
#include <stdio.h>
#line 7 "src/parser.c-l"
#include <stdlib.h>
#line 8 "src/parser.c-l"
#include <string.h>
#line 12 "src/parser.c-l"
#define MAX_GENERIC_NAMES 64

#line 10 "src/parser.c-l"
static node_t *parse_statement(parser_t *p, size_t *pos);
#line 13 "src/parser.c-l"
static size_t block_macro_call(const parser_t *p, size_t i);
#line 14 "src/parser.c-l"
static int is_define(const token_t *t);
#line 20 "src/parser.c-l"
static void *grow(void *items, size_t *cap, size_t item_size);
#line 30 "src/parser.c-l"
node_t *new_node(node_kind_t kind, size_t first, size_t last);
#line 44 "src/parser.c-l"
void add_kid(node_t *parent, node_t *kid);
#line 51 "src/parser.c-l"
void error_at(const parser_t *p, size_t i, const char *msg);
#line 57 "src/parser.c-l"
void error_tok(const parser_t *p, size_t i, const char *before,
               const char *after);
#line 70 "src/parser.c-l"
int is_punct(const token_t *t, const char *text);
#line 74 "src/parser.c-l"
int is_name(const token_t *t, const char *text);
#line 78 "src/parser.c-l"
int is_open(const token_t *t);
#line 82 "src/parser.c-l"
int is_close(const token_t *t);
#line 86 "src/parser.c-l"
static const char *closer_for(const token_t *t);
#line 92 "src/parser.c-l"
static int in_list(const token_t *t, const char *const *list, size_t n);
#line 99 "src/parser.c-l"
int expect(const parser_t *p, size_t i, const char *text);
#line 112 "src/parser.c-l"
size_t match_group(const parser_t *p, size_t open);
#line 145 "src/parser.c-l"
size_t find_stop(const parser_t *p, size_t i, const char *stop1,
                 const char *stop2);
#line 178 "src/parser.c-l"
int is_type_word(const token_t *t);
#line 183 "src/parser.c-l"
static int is_typedef_name(const parser_t *p, const token_t *t);
#line 196 "src/parser.c-l"
static size_t simple_match(const token_t *toks, size_t open);
#line 199 "src/parser.c-l"
static int generic_struct_use(const parser_t *p, size_t i);
#line 220 "src/parser.c-l"
static int generic_header(const parser_t *p, size_t open);
#line 238 "src/parser.c-l"
int starts_type(const parser_t *p, size_t i);
#line 248 "src/parser.c-l"
static size_t simple_match(const token_t *toks, size_t open);
#line 257 "src/parser.c-l"
size_t declarator_name(const token_t *toks, size_t first, size_t end);
#line 306 "src/parser.c-l"
static int call_not_decl(const parser_t *p, size_t i);
#line 332 "src/parser.c-l"
int is_param_name(const parser_t *p, const token_t *t);
#line 341 "src/parser.c-l"
static int looks_like_decl(const parser_t *p, size_t i);
#line 365 "src/parser.c-l"
static int is_not_func_name(const token_t *t);
#line 373 "src/parser.c-l"
static void add_name(node_t *n, size_t name);
#line 381 "src/parser.c-l"
static void add_param_names(const parser_t *p, node_t *func, size_t func_name);
#line 401 "src/parser.c-l"
static int param_named(const parser_t *p, size_t open, size_t close,
                       const token_t *t);
#line 423 "src/parser.c-l"
static int parse_params(parser_t *p, node_t *n, size_t open);
#line 521 "src/parser.c-l"
static void add_typedef(parser_t *p, size_t name);
#line 535 "src/parser.c-l"
static void add_param_typedef(parser_t *p, size_t name);
#line 544 "src/parser.c-l"
static int add_inner_expr(parser_t *p, node_t *decl, size_t first, size_t last);
#line 558 "src/parser.c-l"
static int add_array_size(parser_t *p, node_t *decl, size_t open, size_t close);
#line 570 "src/parser.c-l"
static int add_body_exprs(parser_t *p, node_t *decl, size_t open, size_t close,
                          int is_enum);
#line 623 "src/parser.c-l"
static node_t *parse_decl(parser_t *p, size_t *pos, int allow_func);
#line 774 "src/parser.c-l"
static node_t *expr_or_empty(parser_t *p, size_t first, size_t last,
                             size_t at);
#line 781 "src/parser.c-l"
static node_t *parse_paren_expr(parser_t *p, size_t *pos, const char *what);
#line 802 "src/parser.c-l"
static int add_statement(parser_t *p, size_t *pos, node_t *parent);
#line 811 "src/parser.c-l"
static int add_paren_expr(parser_t *p, size_t *pos, node_t *parent,
                          const char *what);
#line 821 "src/parser.c-l"
static int add_expr(parser_t *p, size_t first, size_t last, node_t *parent);
#line 829 "src/parser.c-l"
static node_t *parse_for(parser_t *p, size_t *pos);
#line 886 "src/parser.c-l"
static node_t *parse_statement(parser_t *p, size_t *pos);
#line 1022 "src/parser.c-l"
static int is_define(const token_t *t);
#line 1032 "src/parser.c-l"
static size_t block_macro_call(const parser_t *p, size_t i);
#line 1048 "src/parser.c-l"
node_t *parse_block(parser_t *p, size_t *pos);
#line 1079 "src/parser.c-l"
static node_t *parse_generic(parser_t *p, size_t *pos);
#line 1178 "src/parser.c-l"
static size_t parse_path(parser_t *p, size_t j);
#line 1190 "src/parser.c-l"
static node_t *parse_import(parser_t *p, size_t *pos, node_kind_t kind);
#line 1224 "src/parser.c-l"
static int uses_name(const parser_t *p, const node_t *n, char **names,
                     size_t count);
#line 1244 "src/parser.c-l"
static size_t struct_defined(const parser_t *p, const node_t *d);
#line 1255 "src/parser.c-l"
static int is_typedef_decl(const parser_t *p, const node_t *n);
#line 1263 "src/parser.c-l"
static int wrap_generic_items(parser_t *p, node_t *file, const node_t *line);
#line 1344 "src/parser.c-l"
static node_t *parse_generic_line(parser_t *p, size_t *pos, const node_t *file);
#line 1426 "src/parser.c-l"
static int parse_import_group(parser_t *p, node_t *file, size_t *pos);
#line 1488 "src/parser.c-l"
node_t *parse(const char *path, const token_list_t *tokens,
              const char *const *types, size_t type_count);
#line 1627 "src/parser.c-l"
void node_free(node_t *n);
#line 1645 "src/parser.c-l"
static const char *node_kind_name(node_kind_t kind);
#line 1697 "src/parser.c-l"
static int is_expr_kind(node_kind_t kind);
#line 1701 "src/parser.c-l"
static void print_token(const token_list_t *tokens, size_t i);
#line 1708 "src/parser.c-l"
static void print_text(const token_list_t *tokens, size_t first, size_t last);
#line 1722 "src/parser.c-l"
static void print_node(const node_t *n, const token_list_t *tokens,
                       int depth);
#line 1802 "src/parser.c-l"
void node_print(const node_t *n, const token_list_t *tokens);
#line 161 "src/parser.c-l"
// ------------------------------------------------------------------
// Types and declarations
// ------------------------------------------------------------------

// Words that can start a declaration or a type name.
static const char *decl_words[] = {
    "void", "char", "short", "int", "long", "float", "double", "signed",
    "unsigned", "_Bool", "bool", "_Complex", "_Imaginary", "__int128",
    "struct", "union", "enum", "typedef",
    "const", "volatile", "restrict", "__restrict", "_Atomic",
    "static", "extern", "auto", "register", "inline", "__inline",
    "_Noreturn", "_Thread_local", "thread_local", "constexpr",
    "_Alignas", "alignas", "typeof", "typeof_unqual", "__typeof__",
    "__attribute__", "__declspec", "__extension__",
    "_Static_assert", "static_assert",
};
#line 16 "src/parser.c-l"
// ------------------------------------------------------------------
// Small helpers (shared with expr.c through parser_internal.h)
// ------------------------------------------------------------------

static void *grow(void *items, size_t *cap, size_t item_size) {
    *cap = *cap ? *cap * 2 : 8;
    void *p = realloc(items, *cap * item_size);
    if (!p) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    return p;
}
#line 30 "src/parser.c-l"
node_t *new_node(node_kind_t kind, size_t first, size_t last) {
    node_t *n = calloc(1, sizeof *n);
    if (!n) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    n->kind = kind;
    n->first = first;
    n->last = last;
    n->name = NO_TOKEN;
    n->op = NO_TOKEN;
    return n;
}
#line 44 "src/parser.c-l"
void add_kid(node_t *parent, node_t *kid) {
    if (parent->kid_count == parent->kid_cap) {
        parent->kids = grow(parent->kids, &parent->kid_cap, sizeof *parent->kids);
    }
    parent->kids[parent->kid_count++] = kid;
}
#line 51 "src/parser.c-l"
void error_at(const parser_t *p, size_t i, const char *msg) {
    const token_t *t = &p->toks[i];
    report("%s:%u:%u: error: %s\n", p->path, t->line, t->col, msg);
    macro_note(p->path, t);
}
#line 57 "src/parser.c-l"
void error_tok(const parser_t *p, size_t i, const char *before,
               const char *after) {
    const token_t *t = &p->toks[i];
    char msg[128];
    if (t->kind == TOK_EOF) {
        snprintf(msg, sizeof msg, "%send of file%s", before, after);
    } else {
        snprintf(msg, sizeof msg, "%s'%.*s'%s", before,
                 (int)(t->len > 40 ? 40 : t->len), t->start, after);
    }
    error_at(p, i, msg);
}
#line 70 "src/parser.c-l"
int is_punct(const token_t *t, const char *text) {
    return t->kind == TOK_PUNCT && tok_is(t, text);
}
#line 74 "src/parser.c-l"
int is_name(const token_t *t, const char *text) {
    return t->kind == TOK_NAME && tok_is(t, text);
}
#line 78 "src/parser.c-l"
int is_open(const token_t *t) {
    return is_punct(t, "(") || is_punct(t, "[") || is_punct(t, "{");
}
#line 82 "src/parser.c-l"
int is_close(const token_t *t) {
    return is_punct(t, ")") || is_punct(t, "]") || is_punct(t, "}");
}
#line 86 "src/parser.c-l"
static const char *closer_for(const token_t *t) {
    if (is_punct(t, "(")) return ")";
    if (is_punct(t, "[")) return "]";
    return "}";
}
#line 92 "src/parser.c-l"
static int in_list(const token_t *t, const char *const *list, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (tok_is(t, list[i])) return 1;
    }
    return 0;
}
#line 99 "src/parser.c-l"
int expect(const parser_t *p, size_t i, const char *text) {
    if (is_punct(&p->toks[i], text)) return 1;

    char before[32];
    snprintf(before, sizeof before, "expected '%s' before ", text);
    error_tok(p, i, before, "");
    return 0;
}
#line 108 "src/parser.c-l"
// ------------------------------------------------------------------
// Brackets
// ------------------------------------------------------------------

size_t match_group(const parser_t *p, size_t open) {
    const char *close = closer_for(&p->toks[open]);
    size_t i = open + 1;

    for (;;) {
        const token_t *t = &p->toks[i];

        if (t->kind == TOK_EOF) {
            error_tok(p, open, "this ", " is never closed");
            return NO_TOKEN;
        }
        if (is_open(t)) {
            i = match_group(p, i);
            if (i == NO_TOKEN) return NO_TOKEN;
            i++;
            continue;
        }
        if (is_close(t)) {
            if (tok_is(t, close)) return i;

            char msg[96];
            snprintf(msg, sizeof msg,
                     "'%.*s' does not match the '%.*s' on line %u",
                     (int)t->len, t->start,
                     (int)p->toks[open].len, p->toks[open].start,
                     p->toks[open].line);
            error_at(p, i, msg);
            return NO_TOKEN;
        }
        i++;
    }
}
#line 145 "src/parser.c-l"
size_t find_stop(const parser_t *p, size_t i, const char *stop1,
                 const char *stop2) {
    for (;;) {
        const token_t *t = &p->toks[i];

        if (t->kind == TOK_EOF) return i;
        if (is_punct(t, stop1) || (stop2 && is_punct(t, stop2))) return i;
        if (is_close(t)) return i;
        if (is_open(t)) {
            i = match_group(p, i);
            if (i == NO_TOKEN) return NO_TOKEN;
        }
        i++;
    }
}
#line 178 "src/parser.c-l"
int is_type_word(const token_t *t) {
    return t->kind == TOK_NAME &&
           in_list(t, decl_words, sizeof decl_words / sizeof decl_words[0]);
}
#line 183 "src/parser.c-l"
static int is_typedef_name(const parser_t *p, const token_t *t) {
    for (size_t i = 0; i < p->typedef_count; i++) {
        const token_t *td = &p->toks[p->typedefs[i]];
        if (td->len == t->len && memcmp(td->start, t->start, t->len) == 0) {
            return 1;
        }
    }
    for (size_t i = 0; i < p->extra_type_count; i++) {
        if (tok_is(t, p->extra_types[i])) return 1;
    }
    return 0;
}
#line 198 "src/parser.c-l"
// Is it  [ ... ] record  with record a generic struct? (a type)
static int generic_struct_use(const parser_t *p, size_t i) {
    if (!is_punct(&p->toks[i], "[")) return 0;
    size_t close = simple_match(p->toks, i);
    const token_t *name = &p->toks[close + 1];
    if (name->kind != TOK_NAME) return 0;
    for (size_t k = 0; k < p->generic_struct_count; k++) {
        const token_t *g = &p->toks[p->generic_structs[k]];
        if (g->len == name->len && memcmp(g->start, name->start, name->len) == 0) {
            return 1;
        }
    }
    // [int]list.t: a type name from an imported module (its generic
    // struct; generics.c checks it really is one)
    for (size_t k = 0; k < p->extra_type_count; k++) {
        if (tok_is(name, p->extra_types[k])) return 1;
    }
    return 0;
}
#line 218 "src/parser.c-l"
// Is it  [T]  or  [K, V]  in front of a generic: only new names, none of
// them a type? ([T] size_t count(...) is a generic, [int]pair x; is not.)
static int generic_header(const parser_t *p, size_t open) {
    size_t close = simple_match(p->toks, open);
    for (size_t i = open + 1; i < close;) {
        const token_t *t = &p->toks[i];
        if (t->kind != TOK_NAME || starts_type(p, i)) return 0;
        size_t j = i + 1;
        if (j != close && is_punct(&p->toks[j], "=")) {     // [T, n = 4]
            j++;
            while (j < close && !is_punct(&p->toks[j], ",")) {
                j = is_open(&p->toks[j]) ? simple_match(p->toks, j) + 1 : j + 1;
            }
        }
        if (j != close && !is_punct(&p->toks[j], ",")) return 0;
        i = j + 1;
    }
    return close > open + 1;
}
#line 238 "src/parser.c-l"
int starts_type(const parser_t *p, size_t i) {
    const token_t *t = &p->toks[i];
    if (generic_struct_use(p, i)) return 1;
    if (t->kind != TOK_NAME) return 0;
    if (is_type_word(t)) return 1;
    return is_typedef_name(p, t);
}
#line 246 "src/parser.c-l"
// Index of the token closing the ( [ { at `open`, counting only
// brackets (the parser already checked they match).
static size_t simple_match(const token_t *toks, size_t open) {
    int depth = 0;
    for (size_t i = open;; i++) {
        if (toks[i].kind == TOK_EOF) return i;
        if (is_open(&toks[i])) depth++;
        if (is_close(&toks[i]) && --depth == 0) return i;
    }
}
#line 257 "src/parser.c-l"
size_t declarator_name(const token_t *toks, size_t first, size_t end) {
    size_t name = NO_TOKEN;

    for (size_t i = first; i < end; i++) {
        const token_t *t = &toks[i];

        if (is_punct(t, "=") || is_punct(t, ":")) break;   // value, bitfield

        if (is_open(t)) {
            size_t close = simple_match(toks, i);
            // int (*fp)(int): the name is inside ( * ... )
            if (is_punct(t, "(") && i + 1 < close &&
                is_punct(&toks[i + 1], "*")) {
                size_t inner = declarator_name(toks, i + 1, close);
                if (inner != NO_TOKEN) return inner;
            }
            i = close;
            continue;
        }

        // __asm__("fopen64") after a name (system headers): not a name
        if (t->kind == TOK_NAME && (tok_is(t, "__asm__") || tok_is(t, "__asm") ||
                                    tok_is(t, "asm"))) {
            if (i + 1 < end && is_punct(&toks[i + 1], "(")) i = simple_match(toks, i + 1);
            continue;
        }
        if (t->kind != TOK_NAME || is_type_word(t)) continue;
        // struct node / union u / enum color: the tag is not declared here
        if (i > first && (is_name(&toks[i - 1], "struct") ||
                          is_name(&toks[i - 1], "union") ||
                          is_name(&toks[i - 1], "enum"))) {
            continue;
        }
        name = i;
    }
    return name;
}
#line 295 "src/parser.c-l"
// Does a declaration start at i?
//
// Yes if it starts with a word like int / static / struct, or with a
// typedef name from this file. Type names from #include files (size_t,
// FILE, uint64_t, ...) are not known, so these patterns count too:
//     name name ...      size_t n = 0;
//     name * name ...    FILE *f;    (as a statement, a * b; does nothing)
//     name [..]          point[..] ps;  char *[..] names;  (a slice type)
// Name ( ... ) at i, with something in the ( ) that a declarator can't
// have (s.value, 3, "x", &x, a + b): a call, not  T (x);  (Show(s.value)
// with Show a generic's type name given a function).
static int call_not_decl(const parser_t *p, size_t i) {
    if (p->toks[i].kind != TOK_NAME || !is_punct(&p->toks[i + 1], "(")) return 0;
    size_t close = simple_match(p->toks, i + 1);
    int square = 0;
    for (size_t k = i + 2; k < close; k++) {
        const token_t *t = &p->toks[k];
        if (is_punct(t, "[")) square++;
        else if (is_punct(t, "]")) square--;
        if (square > 0) continue;                    // int (a[3]): sizes
        if (t->kind == TOK_STRING || t->kind == TOK_CHAR || t->kind == TOK_NUMBER) {
            return 1;
        }
        if (t->kind != TOK_PUNCT) continue;
        static const char *not_in[] = {
            ".", "->", "&", "+", "-", "!", "~", "=", "<", ">", "?", "%", "/",
            "|", "^", "==", "!=", "<=", ">=", "&&", "||", "<<", ">>", "++", "--",
        };
        for (size_t n = 0; n < sizeof not_in / sizeof not_in[0]; n++) {
            if (tok_is(t, not_in[n])) return 1;
        }
    }
    return 0;
}
#line 330 "src/parser.c-l"
// Is t one of the type names of the generic being parsed (T in [T] ...,
// or a #generic name)?
int is_param_name(const parser_t *p, const token_t *t) {
    for (size_t i = 0; i < p->typedef_count; i++) {
        if (!p->param_typedef || !p->param_typedef[i]) continue;
        const token_t *td = &p->toks[p->typedefs[i]];
        if (td->len == t->len && memcmp(td->start, t->start, t->len) == 0) return 1;
    }
    return 0;
}
#line 341 "src/parser.c-l"
static int looks_like_decl(const parser_t *p, size_t i) {
    if (is_typedef_name(p, &p->toks[i]) && call_not_decl(p, i)) return 0;
    // Shrink(l); with Shrink a generic's type name: a call (T given a
    // function). T (*f)(int); is still a declaration.
    if (is_param_name(p, &p->toks[i]) && is_punct(&p->toks[i + 1], "(") &&
        !is_punct(&p->toks[i + 2], "*")) {
        return 0;
    }
    if (starts_type(p, i)) return 1;
    if (p->toks[i].kind != TOK_NAME) return 0;

    size_t j = i + 1;
    if (p->toks[j].kind == TOK_NAME) return 1;
    while (is_punct(&p->toks[j], "*")) j++;
    if (is_punct(&p->toks[j], "[") && is_punct(&p->toks[j + 1], "..") &&
        is_punct(&p->toks[j + 2], "]")) {
        return 1;
    }
    if (j == i + 1) return 0;
    return p->toks[j].kind == TOK_NAME;
}
#line 363 "src/parser.c-l"
// Names followed by ( that are not a function name, like
// int f(void) __attribute__((noreturn)) { ... }
static int is_not_func_name(const token_t *t) {
    static const char *names[] = {
        "__attribute__", "__declspec", "__asm__", "__asm", "asm",
        "_Alignas", "alignas", "sizeof", "typeof", "__typeof__",
    };
    return in_list(t, names, sizeof names / sizeof names[0]);
}
#line 373 "src/parser.c-l"
static void add_name(node_t *n, size_t name) {
    if (n->name_count == n->name_cap) {
        n->names = grow(n->names, &n->name_cap, sizeof *n->names);
    }
    n->names[n->name_count++] = name;
}
#line 380 "src/parser.c-l"
// The parameter names of a function: func_name ( params )
static void add_param_names(const parser_t *p, node_t *func, size_t func_name) {
    size_t open = func_name + 1;
    if (!is_punct(&p->toks[open], "(")) return;
    size_t close = simple_match(p->toks, open);

    size_t part = open + 1;
    for (size_t i = open + 1; i <= close; i++) {
        if (is_open(&p->toks[i]) && i < close) {
            i = simple_match(p->toks, i);
            continue;
        }
        if (i == close || is_punct(&p->toks[i], ",")) {
            size_t name = declarator_name(p->toks, part, i);
            if (name != NO_TOKEN) add_name(func, name);
            part = i + 1;
        }
    }
}
#line 400 "src/parser.c-l"
// Is there a parameter named like t in the list open .. close?
static int param_named(const parser_t *p, size_t open, size_t close,
                       const token_t *t) {
    size_t part = open + 1;
    for (size_t i = open + 1; i <= close; i++) {
        if (i < close && is_open(&p->toks[i])) {
            i = simple_match(p->toks, i);
            continue;
        }
        if (i < close && !is_punct(&p->toks[i], ",")) continue;
        size_t name = declarator_name(p->toks, part, i);
        if (name != NO_TOKEN && p->toks[name].len == t->len &&
            memcmp(p->toks[name].start, t->start, t->len) == 0) {
            return 1;
        }
        part = i + 1;
    }
    return 0;
}
#line 420 "src/parser.c-l"
// The parameters of the function whose ( is at `open`: their default
// values (int b = 2) go into n->defaults. Only the last ones can have
// one. Returns 0 on error.
static int parse_params(parser_t *p, node_t *n, size_t open) {
    size_t close = simple_match(p->toks, open);
    size_t count = 0;
    node_t **defaults = NULL;
    size_t cap = 0;
    int any = 0;
    // () and (void): no parameters
    if (close == open + 1 ||
        (close == open + 2 && is_name(&p->toks[open + 1], "void"))) {
        n->param_count = 0;
        return 1;
    }
    size_t part = open + 1;
    for (size_t i = open + 1; i <= close; i++) {
        if (i < close && is_open(&p->toks[i])) {
            i = simple_match(p->toks, i);
            continue;
        }
        if (i < close && !is_punct(&p->toks[i], ",")) continue;
        if (is_punct(&p->toks[part], "...")) {         // f(int a, ...)
            part = i + 1;
            continue;
        }
        // one parameter: part .. i-1; its value after an = (not in ( ))
        size_t eq = NO_TOKEN;
        for (size_t k = part; k < i; k++) {
            if (is_open(&p->toks[k])) {
                k = simple_match(p->toks, k);
                continue;
            }
            if (is_punct(&p->toks[k], "=")) {
                eq = k;
                break;
            }
        }
        node_t *value = NULL;
        if (eq != NO_TOKEN) {
            if (eq + 1 == i) {
                error_tok(p, i, "expected a default value before ", "");
                goto fail;
            }
            value = parse_init_range(p, eq + 1, i - 1);    // stops at ,
            if (!value) goto fail;
            any = 1;
        } else if (any) {
            size_t name = declarator_name(p->toks, part, i);
            char msg[200];
            if (name != NO_TOKEN) {
                snprintf(msg, sizeof msg, "parameter '%.*s' needs a default "
                         "value too: only the last parameters can have one",
                         (int)p->toks[name].len, p->toks[name].start);
            } else {
                snprintf(msg, sizeof msg, "this parameter needs a default "
                         "value too: only the last parameters can have one");
            }
            error_at(p, name != NO_TOKEN ? name : part, msg);
            goto fail;
        }
        if (count == cap) defaults = grow(defaults, &cap, sizeof *defaults);
        defaults[count++] = value;
        part = i + 1;
    }
    // A value can't use the parameters: it is worked out at each call,
    // where they don't exist (f(1) -> f(1, by + 1) would read the
    // caller's by).
    for (size_t k = 0; any && k < count; k++) {
        if (!defaults[k]) continue;
        for (size_t t = defaults[k]->first; t <= defaults[k]->last; t++) {
            const token_t *u = &p->toks[t];
            if (u->kind != TOK_NAME) continue;
            if (t > 0 && (is_punct(&p->toks[t - 1], ".") ||
                          is_punct(&p->toks[t - 1], "->"))) {
                continue;                              // a field: s.by
            }
            if (param_named(p, open, close, u)) {
                char msg[200];
                snprintf(msg, sizeof msg, "a default value can't use the "
                         "parameter '%.*s': it is worked out at each call",
                         (int)u->len, u->start);
                error_at(p, t, msg);
                goto fail;
            }
        }
    }
    n->param_count = count;
    if (any) {
        n->defaults = defaults;
    } else {
        free(defaults);
    }
    return 1;

fail:
    for (size_t k = 0; k < count; k++) node_free(defaults[k]);
    free(defaults);
    return 0;
}
#line 521 "src/parser.c-l"
static void add_typedef(parser_t *p, size_t name) {
    if (p->typedef_count == p->typedef_cap) {
        p->typedefs = grow(p->typedefs, &p->typedef_cap, sizeof *p->typedefs);
        p->param_typedef = realloc(p->param_typedef, p->typedef_cap);
        if (!p->param_typedef) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
    }
    p->param_typedef[p->typedef_count] = 0;
    p->typedefs[p->typedef_count++] = name;
}
#line 534 "src/parser.c-l"
// A generic's type name: a type, and Name(x); is a call (see parser_t).
static void add_param_typedef(parser_t *p, size_t name) {
    add_typedef(p, name);
    p->param_typedef[p->typedef_count - 1] = 1;
}
#line 540 "src/parser.c-l"
// The expression first .. last (inside [ ], an enum's = value, a bit
// field's width) as a kid of decl, so c-like's rewrites reach it too.
// In a C header (quiet) one that can't be read is just left as it is.
// Returns 0 on error.
static int add_inner_expr(parser_t *p, node_t *decl, size_t first, size_t last) {
    if (first > last) return 1;
    for (size_t k = first; k <= last; k++) {
        if (p->toks[k].kind == TOK_DIRECTIVE) return quiet_errors > 0;
    }
    // (no , inside: an enum's values are separated by , )
    node_t *e = parse_init_range(p, first, last);
    if (!e) return quiet_errors > 0;
    add_kid(decl, e);
    return 1;
}
#line 556 "src/parser.c-l"
// [ size ] at open (closed at close): its expression, unless it is [],
// [[attribute]], [T]name (a generic type) or [..] (a slice type).
static int add_array_size(parser_t *p, node_t *decl, size_t open, size_t close) {
    if (close == open + 1 || is_punct(&p->toks[open + 1], "[") ||
        (close == open + 2 && is_punct(&p->toks[open + 1], "..")) ||   // int[..]
        p->toks[close + 1].kind == TOK_NAME) {
        return 1;
    }
    return add_inner_expr(p, decl, open + 1, close - 1);
}
#line 567 "src/parser.c-l"
// The expressions in a struct / union / enum body { ... } (open .. close)
// of decl: enum values (A = 1 <<< 3), array sizes, bit field widths, and
// the same in bodies inside it.
static int add_body_exprs(parser_t *p, node_t *decl, size_t open, size_t close,
                          int is_enum) {
    const token_t *toks = p->toks;
    size_t i = open + 1;
    while (i < close) {
        const token_t *t = &toks[i];
        if (is_punct(t, "{")) {                      // a body inside it
            size_t c = simple_match(toks, i);
            int inner_enum = (i >= 1 && is_name(&toks[i - 1], "enum")) ||
                             (i >= 2 && is_name(&toks[i - 2], "enum") &&
                              toks[i - 1].kind == TOK_NAME);
            if (!add_body_exprs(p, decl, i, c, inner_enum)) return 0;
            i = c + 1;
        } else if (is_punct(t, "(")) {               // int (*f)(int a[3])
            i = simple_match(toks, i) + 1;
        } else if (is_punct(t, "[")) {
            size_t c = simple_match(toks, i);
            if (!add_array_size(p, decl, i, c)) return 0;
            i = c + 1;
        } else if ((is_enum && is_punct(t, "=")) || (!is_enum && is_punct(t, ":"))) {
            // A = value  /  unsigned b : width   (up to , ; } or a # line)
            size_t end = i + 1;
            int depth = 0;
            while (end < close) {
                const token_t *u = &toks[end];
                if (is_open(u)) depth++;
                if (is_close(u)) depth--;
                if (depth == 0 && (is_punct(u, ",") || is_punct(u, ";") ||
                                   u->kind == TOK_DIRECTIVE)) {
                    break;
                }
                end++;
            }
            if (!add_inner_expr(p, decl, i + 1, end - 1)) return 0;
            i = end;
        } else {
            i++;
        }
    }
    return 1;
}
#line 612 "src/parser.c-l"
// Reads a declaration ending with ";", or (if allow_func) a function
// definition: ... name(params) { body }.
//
// A { right after a ) means a function body — but not after an "=":
// int *p = (int[]){1, 2}; is a variable.
//
// The declared names go into node->names (see declarator_name). For
// "typedef" they are also remembered as type names, e.g. point_t in
// typedef struct { ... } point_t;  and fn_t in  typedef int (*fn_t)(int);
//
// Not parsed yet: expressions inside enum { }, struct { } and [ ].
static node_t *parse_decl(parser_t *p, size_t *pos, int allow_func) {
    size_t start = *pos;
    size_t i = start;
    node_t *decl = new_node(NODE_DECL, start, start);

    size_t func_name = NO_TOKEN;   // the last "name(" seen
    int saw_assign = 0;
    int is_typedef = 0;
    size_t part = start;           // start of the part before the next ,
                                   // (NO_TOKEN: its name is recorded)

    for (;;) {
        const token_t *t = &p->toks[i];

        if (t->kind == TOK_EOF) {
            decl->last = i > start ? i - 1 : start;
            break;
        }

        // int a = 1, *b;  -> at "=", "," and ";" a part ends: record its name
        if (is_punct(t, "=") || is_punct(t, ",") || is_punct(t, ";")) {
            if (part != NO_TOKEN) {
                size_t name = declarator_name(p->toks, part, i);
                if (name != NO_TOKEN) {
                    add_name(decl, name);
                    if (is_typedef) add_typedef(p, name);
                }
            }
            part = is_punct(t, ",") ? i + 1 : NO_TOKEN;
        }

        if (is_punct(t, ";")) {
            decl->last = i;
            i++;
            break;
        }

        if (is_punct(t, ",")) {
            i++;
            continue;
        }

        if (t->kind == TOK_NAME) {
            if (tok_is(t, "typedef")) is_typedef = 1;
            i++;
            continue;
        }

        if (is_punct(t, "=")) {
            // the value runs until the next , or ;
            saw_assign = 1;
            size_t stop = find_stop(p, i + 1, ",", ";");
            if (stop == NO_TOKEN) goto fail;
            if (stop == i + 1) {
                error_tok(p, stop, "expected a value before ", "");
                goto fail;
            }
            node_t *value = parse_init_range(p, i + 1, stop - 1);
            if (!value) goto fail;
            add_kid(decl, value);
            i = stop;
            continue;
        }

        if (is_punct(t, "(") || is_punct(t, "[")) {
            if (is_punct(t, "(") && i > start &&
                p->toks[i - 1].kind == TOK_NAME &&
                !is_not_func_name(&p->toks[i - 1])) {
                func_name = i - 1;
                // its parameters' default values (int b = 2)
                node_t tmp;
                memset(&tmp, 0, sizeof tmp);
                if (!parse_params(p, &tmp, i)) goto fail;
                if (tmp.defaults && decl->defaults) {
                    error_at(p, func_name, "write each function with default "
                             "values in its own declaration");
                    for (size_t k = 0; k < tmp.param_count; k++) node_free(tmp.defaults[k]);
                    free(tmp.defaults);
                    goto fail;
                }
                if (tmp.defaults || !decl->defaults) {
                    decl->defaults = tmp.defaults;
                    decl->param_count = tmp.param_count;
                    decl->defaults_for = func_name;
                }
            }
            size_t close = match_group(p, i);
            if (close == NO_TOKEN) goto fail;
            if (is_punct(t, "[") && !add_array_size(p, decl, i, close)) goto fail;
            i = close + 1;
            continue;
        }

        if (is_punct(t, "{")) {
            size_t close = match_group(p, i);
            if (close == NO_TOKEN) goto fail;

            if (allow_func && !saw_assign && i > start &&
                is_punct(&p->toks[i - 1], ")")) {
                // the function takes over the parameters' defaults
                node_t **defaults = decl->defaults;
                size_t param_count = decl->param_count;
                decl->defaults = NULL;
                node_free(decl);
                node_t *func = new_node(NODE_FUNC, start, close);
                func->name = func_name;
                func->defaults = defaults;
                func->param_count = param_count;
                if (func_name != NO_TOKEN) add_param_names(p, func, func_name);
                node_t *body = parse_block(p, &i);
                if (!body) {
                    node_free(func);
                    return NULL;
                }
                add_kid(func, body);
                *pos = i;
                return func;
            }

            // struct / union / enum body: the expressions in it
            int is_enum = (i > start && is_name(&p->toks[i - 1], "enum")) ||
                          (i > start + 1 && is_name(&p->toks[i - 2], "enum") &&
                           p->toks[i - 1].kind == TOK_NAME);
            if (!add_body_exprs(p, decl, i, close, is_enum)) goto fail;
            i = close + 1;
            continue;
        }

        if (is_close(t)) {
            if (i == start) error_tok(p, i, "unexpected ", "");
            else error_tok(p, i, "expected ';' before ", "");
            goto fail;
        }

        i++;
    }

    *pos = i;
    return decl;

fail:
    node_free(decl);
    return NULL;
}
#line 768 "src/parser.c-l"
// ------------------------------------------------------------------
// Statements
// ------------------------------------------------------------------

// The expression first..last, or an EMPTY node at `at` if there are no
// tokens (first > last), e.g. the missing parts of for (;;).
static node_t *expr_or_empty(parser_t *p, size_t first, size_t last,
                             size_t at) {
    if (first > last) return new_node(NODE_EMPTY, at, at);
    return parse_expr_range(p, first, last);
}
#line 780 "src/parser.c-l"
// Reads "( expression )" at *pos, e.g. the condition of if / while.
static node_t *parse_paren_expr(parser_t *p, size_t *pos, const char *what) {
    size_t open = *pos;
    if (!is_punct(&p->toks[open], "(")) {
        char before[48];
        snprintf(before, sizeof before, "expected '(' after %s, found ", what);
        error_tok(p, open, before, "");
        return NULL;
    }
    size_t close = match_group(p, open);
    if (close == NO_TOKEN) return NULL;
    if (close == open + 1) {
        char msg[48];
        snprintf(msg, sizeof msg, "%s needs a value inside ( )", what);
        error_at(p, close, msg);
        return NULL;
    }
    *pos = close + 1;
    return parse_expr_range(p, open + 1, close - 1);
}
#line 801 "src/parser.c-l"
// Reads the statement at *pos and adds it to parent. Returns 0 on error.
static int add_statement(parser_t *p, size_t *pos, node_t *parent) {
    node_t *s = parse_statement(p, pos);
    if (!s) return 0;
    add_kid(parent, s);
    if (s->last > parent->last) parent->last = s->last;
    return 1;
}
#line 810 "src/parser.c-l"
// Reads ( expression ) at *pos and adds it to parent. Returns 0 on error.
static int add_paren_expr(parser_t *p, size_t *pos, node_t *parent,
                          const char *what) {
    node_t *e = parse_paren_expr(p, pos, what);
    if (!e) return 0;
    add_kid(parent, e);
    return 1;
}
#line 819 "src/parser.c-l"
// Parses first..last as an expression and adds it to parent.
// Returns 0 on error.
static int add_expr(parser_t *p, size_t first, size_t last, node_t *parent) {
    node_t *e = parse_expr_range(p, first, last);
    if (!e) return 0;
    add_kid(parent, e);
    return 1;
}
#line 828 "src/parser.c-l"
// for ( init ; condition ; step ) body
static node_t *parse_for(parser_t *p, size_t *pos) {
    size_t i = *pos + 1;
    node_t *n = new_node(NODE_FOR, *pos, *pos);

    if (!is_punct(&p->toks[i], "(")) {
        error_tok(p, i, "expected '(' after for, found ", "");
        goto fail;
    }
    size_t close = match_group(p, i);
    if (close == NO_TOKEN) goto fail;
    i++;

    // init: nothing, a declaration, or an expression
    if (is_punct(&p->toks[i], ";")) {
        add_kid(n, new_node(NODE_EMPTY, i, i));
        i++;
    } else if (looks_like_decl(p, i)) {
        node_t *d = parse_decl(p, &i, 0);
        if (!d) goto fail;
        add_kid(n, d);
    } else {
        size_t stop = find_stop(p, i, ";", NULL);
        if (stop == NO_TOKEN || !expect(p, stop, ";")) goto fail;
        if (!add_expr(p, i, stop - 1, n)) goto fail;
        i = stop + 1;
    }

    // condition
    size_t stop = find_stop(p, i, ";", NULL);
    if (stop == NO_TOKEN || !expect(p, stop, ";")) goto fail;
    node_t *cond = expr_or_empty(p, i, stop - 1, stop);
    if (!cond) goto fail;
    add_kid(n, cond);
    i = stop + 1;

    // step: the rest up to )
    stop = find_stop(p, i, ";", NULL);
    if (stop == NO_TOKEN) goto fail;
    if (stop != close) {
        error_at(p, stop, "too many ';' in for ( ; ; )");
        goto fail;
    }
    node_t *step = expr_or_empty(p, i, close - 1, close);
    if (!step) goto fail;
    add_kid(n, step);

    i = close + 1;
    if (!add_statement(p, &i, n)) goto fail;
    *pos = i;
    return n;

fail:
    node_free(n);
    return NULL;
}
#line 885 "src/parser.c-l"
// Reads one statement.
static node_t *parse_statement(parser_t *p, size_t *pos) {
    size_t i = *pos;
    const token_t *t = &p->toks[i];
    node_t *n = NULL;

    if (is_punct(t, "{")) return parse_block(p, pos);

    if (is_punct(t, ";")) {
        *pos = i + 1;
        return new_node(NODE_EMPTY, i, i);
    }

    if (is_name(t, "if")) {
        n = new_node(NODE_IF, i, i);
        i++;
        if (!add_paren_expr(p, &i, n, "if")) goto fail;
        if (!add_statement(p, &i, n)) goto fail;
        if (is_name(&p->toks[i], "else")) {
            i++;
            if (!add_statement(p, &i, n)) goto fail;
        }
    } else if (is_name(t, "while") || is_name(t, "switch")) {
        int is_while = is_name(t, "while");
        n = new_node(is_while ? NODE_WHILE : NODE_SWITCH, i, i);
        i++;
        if (!add_paren_expr(p, &i, n, is_while ? "while" : "switch")) goto fail;
        if (!add_statement(p, &i, n)) goto fail;
    } else if (is_name(t, "do")) {
        n = new_node(NODE_DO, i, i);
        i++;
        if (!add_statement(p, &i, n)) goto fail;
        if (!is_name(&p->toks[i], "while")) {
            error_tok(p, i, "expected 'while' after do { }, found ", "");
            goto fail;
        }
        i++;
        if (!add_paren_expr(p, &i, n, "while")) goto fail;
        if (!expect(p, i, ";")) goto fail;
        n->last = i;
        i++;
    } else if (is_name(t, "for")) {
        n = parse_for(p, &i);
        if (!n) return NULL;
    } else if (is_name(t, "case")) {
        size_t stop = find_stop(p, i + 1, ":", NULL);
        if (stop == NO_TOKEN || !expect(p, stop, ":")) return NULL;
        if (stop == i + 1) {
            error_at(p, stop, "case needs a value");
            return NULL;
        }
        n = new_node(NODE_CASE, i, stop);
        if (!add_expr(p, i + 1, stop - 1, n)) goto fail;
        i = stop + 1;
    } else if (is_name(t, "default")) {
        if (!expect(p, i + 1, ":")) return NULL;
        n = new_node(NODE_DEFAULT, i, i + 1);
        i += 2;
    } else if (is_name(t, "return")) {
        size_t stop = find_stop(p, i + 1, ";", NULL);
        if (stop == NO_TOKEN || !expect(p, stop, ";")) return NULL;
        n = new_node(NODE_RETURN, i, stop);
        if (stop > i + 1 && is_punct(&p->toks[i + 1], "{")) {
            // return { ... };  (c-like: the type is the function's)
            node_t *list = parse_init_range(p, i + 1, stop - 1);
            if (!list) goto fail;
            add_kid(n, list);
        } else if (stop > i + 1 && !add_expr(p, i + 1, stop - 1, n)) {
            goto fail;
        }
        i = stop + 1;
    } else if (is_name(t, "break") || is_name(t, "continue")) {
        if (!expect(p, i + 1, ";")) return NULL;
        n = new_node(is_name(t, "break") ? NODE_BREAK : NODE_CONTINUE,
                     i, i + 1);
        i += 2;
    } else if (is_name(t, "goto")) {
        size_t stop = find_stop(p, i + 1, ";", NULL);
        if (stop == NO_TOKEN || !expect(p, stop, ";")) return NULL;
        if (stop == i + 1) {
            error_at(p, stop, "goto needs a label");
            return NULL;
        }
        n = new_node(NODE_GOTO, i, stop);
        if (stop == i + 2 && p->toks[i + 1].kind == TOK_NAME) {
            n->name = i + 1;                                  // goto name;
        } else if (!add_expr(p, i + 1, stop - 1, n)) {        // goto *p;
            goto fail;
        }
        i = stop + 1;
    } else if (is_name(t, "defer")) {
        // defer statement;  — the statement is run when the block ends
        n = new_node(NODE_DEFER, i, i);
        i++;
        if (!add_statement(p, &i, n)) goto fail;
        n->last = i - 1;     // includes the ; of an expression statement
    } else if (is_name(t, "else")) {
        error_at(p, i, "else without if");
        return NULL;
    } else if (t->kind == TOK_NAME && is_punct(&p->toks[i + 1], ":")) {
        n = new_node(NODE_LABEL, i, i + 1);
        n->name = i;
        i += 2;
    } else if (block_macro_call(p, i) != NO_TOKEN) {
        // EACH(n, i, { ... }): a macro given a block needs no ; after
        // it (it is a statement of its own, like a for)
        size_t close = block_macro_call(p, i);
        n = parse_call_only(p, i, close);
        if (!n) return NULL;
        n->flags |= NODE_STATEMENT;
        i = close + 1;
    } else if (looks_like_decl(p, i)) {
        return parse_decl(p, pos, 0);
    } else {
        // expression statement: everything up to ;
        size_t stop = find_stop(p, i, ";", NULL);
        if (stop == NO_TOKEN) return NULL;
        if (stop == i) {
            error_tok(p, i, "unexpected ", "");
            return NULL;
        }
        if (!expect(p, stop, ";")) return NULL;
        n = parse_expr_range(p, i, stop - 1);
        if (!n) return NULL;
        n->flags |= NODE_STATEMENT;               // x.f(); (nothing takes it)
        i = stop + 1;
    }

    *pos = i;
    return n;

fail:
    node_free(n);
    return NULL;
}
#line 1021 "src/parser.c-l"
// Is t a #define line?
static int is_define(const token_t *t) {
    if (t->kind != TOK_DIRECTIVE) return 0;
    size_t i = 1;
    while (i < t->len && (t->start[i] == ' ' || t->start[i] == '\t')) i++;
    return t->len - i > 6 && memcmp(t->start + i, "define", 6) == 0 &&
           (t->start[i + 6] == ' ' || t->start[i + 6] == '\t');
}
#line 1030 "src/parser.c-l"
// NAME( ... ) at i with a block among its arguments and no ; after
// it: the ) (else NO_TOKEN).
static size_t block_macro_call(const parser_t *p, size_t i) {
    if (p->toks[i].kind != TOK_NAME || !is_punct(&p->toks[i + 1], "(")) {
        return NO_TOKEN;
    }
    size_t close = match_group(p, i + 1);
    if (close == NO_TOKEN || is_punct(&p->toks[close + 1], ";")) return NO_TOKEN;
    for (size_t k = i + 2; k < close; k++) {
        if (block_arg(p, k)) return close;
        if (is_open(&p->toks[k])) {
            k = match_group(p, k);
            if (k == NO_TOKEN) return NO_TOKEN;
        }
    }
    return NO_TOKEN;
}
#line 1048 "src/parser.c-l"
node_t *parse_block(parser_t *p, size_t *pos) {
    size_t open = *pos;
    size_t close = match_group(p, open);
    if (close == NO_TOKEN) return NULL;

    node_t *block = new_node(NODE_BLOCK, open, close);
    size_t i = open + 1;

    while (i < close) {
        if (p->toks[i].kind == TOK_DIRECTIVE) {   // # lines are skipped
            i++;
            continue;
        }
        node_t *s = parse_statement(p, &i);
        if (!s) {
            node_free(block);
            return NULL;
        }
        add_kid(block, s);
    }

    *pos = close + 1;
    return block;
}
#line 1073 "src/parser.c-l"
// ------------------------------------------------------------------
// File
// ------------------------------------------------------------------

// [T] T max(T a, T b) { ... }   (only at the top level of a file)
// Inside, T counts as a type name.
static node_t *parse_generic(parser_t *p, size_t *pos) {
    size_t open = *pos;
    size_t close = match_group(p, open);
    if (close == NO_TOKEN) return NULL;

    node_t *g = new_node(NODE_GENERIC_DEF, open, close);
    size_t old_typedefs = p->typedef_count;
    for (size_t i = open + 1; i < close;) {
        if (p->toks[i].kind != TOK_NAME) {
            error_tok(p, i, "expected a type name like T in [ ], found ", "");
            goto fail;
        }
        add_name(g, i);
        add_param_typedef(p, i);           // T is a type inside the generic
        size_t j = i + 1;
        size_t first = NO_TOKEN;
        if (j < close && is_punct(&p->toks[j], "=")) {     // times = 2
            first = ++j;
            while (j < close && !is_punct(&p->toks[j], ",")) {
                j = is_open(&p->toks[j]) ? simple_match(p->toks, j) + 1 : j + 1;
            }
            if (j == first) {
                error_at(p, first - 1, "expected a default type after =");
                goto fail;
            }
        } else if (g->type_default) {
            error_at(p, i, "this type name needs a default too: the ones after "
                     "a default must have one (like a function's)");
            goto fail;
        }
        if (first != NO_TOKEN && !g->type_default) {
            g->type_default = malloc(64 * sizeof *g->type_default);
            g->type_default_end = malloc(64 * sizeof *g->type_default_end);
            if (!g->type_default || !g->type_default_end) {
                fprintf(stderr, "clc: out of memory\n");
                exit(1);
            }
            for (size_t k = 0; k < 64; k++) g->type_default[k] = NO_TOKEN;
        }
        if (g->name_count > 64) {
            error_at(p, i, "too many type names in [ ]");
            goto fail;
        }
        if (g->type_default) {
            g->type_default[g->name_count - 1] = first;
            g->type_default_end[g->name_count - 1] = j;
        }
        if (j < close && !expect(p, j, ",")) goto fail;
        i = j + 1;
    }
    if (g->name_count == 0) {
        error_at(p, close, "a generic needs at least one type name in [ ]");
        goto fail;
    }

    size_t i = close + 1;
    // [K, V] struct record { ... };  the struct's name (record)
    size_t tag = NO_TOKEN;
    if ((is_name(&p->toks[i], "struct") || is_name(&p->toks[i], "union")) &&
        p->toks[i + 1].kind == TOK_NAME && is_punct(&p->toks[i + 2], "{")) {
        tag = i + 1;
    }
    int is_typedef = is_name(&p->toks[i], "typedef");
    node_t *item = parse_decl(p, &i, 1);
    if (!item) goto fail;
    if (is_typedef && item->kind == NODE_DECL && item->name_count == 1) {
        tag = item->names[0];              // [T] typedef T *ptr_to;
    } else if (item->kind != NODE_FUNC && (tag == NO_TOKEN || item->name_count > 0)) {
        node_free(item);
        error_at(p, close + 1, "after [T] comes a function with its { body }, "
                 "a struct ([K, V] struct name { ... };) or a typedef of one "
                 "name ([T] typedef T *ptr_to;)");
        goto fail;
    }
    add_kid(g, item);
    if (tag != NO_TOKEN) {                 // [int]record is a type from now on
        if (p->generic_struct_count == p->generic_struct_cap) {
            p->generic_structs = grow(p->generic_structs, &p->generic_struct_cap,
                                      sizeof *p->generic_structs);
        }
        p->generic_structs[p->generic_struct_count++] = tag;
    }
    g->last = item->last;
    p->typedef_count = old_typedefs;       // T is only a type in there
    *pos = i;
    return g;

fail:
    p->typedef_count = old_typedefs;
    node_free(g);
    return NULL;
}
#line 1172 "src/parser.c-l"
// #import name  #import name as alias  #module name
// (only at the top level of a file)
// #import bitset   #import bitset as bs   #import bitset as _
// #module bitset    (the line ends it; no ;)
// A module path at token j: name, or name/name/... (on one line). Its
// last name's token, or NO_TOKEN after an error.
static size_t parse_path(parser_t *p, size_t j) {
    unsigned line = p->toks[j].line;
    while (is_punct(&p->toks[j + 1], "/") && p->toks[j + 1].line == line) {
        if (p->toks[j + 2].kind != TOK_NAME || p->toks[j + 2].line != line) {
            error_at(p, j + 1, "expected a folder or module name after /");
            return NO_TOKEN;
        }
        j += 2;
    }
    return j;
}
#line 1190 "src/parser.c-l"
static node_t *parse_import(parser_t *p, size_t *pos, node_kind_t kind) {
    size_t i = *pos;
    unsigned line = p->toks[i].line;
    const char *word = kind == NODE_IMPORT ? "#import" : "#module";
    // (the lexer makes #import one token only if a name follows it)
    size_t name = kind == NODE_IMPORT ? parse_path(p, i + 1) : i + 1;
    if (name == NO_TOKEN) return NULL;
    size_t last = name;
    size_t alias = NO_TOKEN;
    if (kind == NODE_IMPORT && is_name(&p->toks[name + 1], "as") &&
        p->toks[name + 1].line == line) {
        if (p->toks[name + 2].kind != TOK_NAME || p->toks[name + 2].line != line) {
            error_at(p, name + 1, "expected a name after as");
            return NULL;
        }
        alias = last = name + 2;
    }
    const token_t *after = &p->toks[last + 1];
    if (after->kind != TOK_EOF && after->line == line) {
        char msg[120];
        snprintf(msg, sizeof msg, "nothing else can be on a %s line "
                 "(found '%.*s')", word, (int)after->len, after->start);
        error_at(p, last + 1, msg);
        return NULL;
    }
    node_t *n = new_node(kind, i, last);
    n->name = name;                       // net/http: http
    if (alias != NO_TOKEN) add_name(n, alias);
    *pos = last + 1;
    return n;
}
#line 1222 "src/parser.c-l"
// Does item n have a name token with the text of one of names[] (token
// texts in toks)?
static int uses_name(const parser_t *p, const node_t *n, char **names,
                     size_t count) {
    for (size_t i = n->first; i <= n->last; i++) {
        const token_t *t = &p->toks[i];
        if (t->kind != TOK_NAME) continue;
        if (i > n->first && (is_punct(&p->toks[i - 1], ".") ||
                             is_punct(&p->toks[i - 1], "->"))) {
            continue;                                // a field: x.Type
        }
        for (size_t k = 0; k < count; k++) {
            if (t->len == strlen(names[k]) && memcmp(t->start, names[k], t->len) == 0) {
                return 1;
            }
        }
    }
    return 0;
}
#line 1242 "src/parser.c-l"
// The struct / union name defined by declaration d (struct List { ... }),
// or NO_TOKEN.
static size_t struct_defined(const parser_t *p, const node_t *d) {
    for (size_t i = d->first; i + 2 <= d->last; i++) {
        if ((is_name(&p->toks[i], "struct") || is_name(&p->toks[i], "union")) &&
            p->toks[i + 1].kind == TOK_NAME && is_punct(&p->toks[i + 2], "{")) {
            return i + 1;
        }
    }
    return NO_TOKEN;
}
#line 1254 "src/parser.c-l"
// Is declaration n a typedef of one name (typedef T *ptr_to;)?
static int is_typedef_decl(const parser_t *p, const node_t *n) {
    return n->name_count == 1 && is_name(&p->toks[n->first], "typedef");
}
#line 1259 "src/parser.c-l"
// #generic Type: every function and struct of the module that uses Type
// (or a struct that does, like List) becomes generic, as if written with
// [Type] in front: wrapped in a GENERIC_DEF (module_generic 1). Returns 0
// on error (something else uses Type: a typedef, a variable, ...).
static int wrap_generic_items(parser_t *p, node_t *file, const node_t *line) {
    char *names[64];
    size_t count = 0;
    for (size_t k = 0; k < line->name_count && count < 64; k++) {
        const token_t *t = &p->toks[line->names[k]];
        names[count] = malloc(t->len + 1);
        memcpy(names[count], t->start, t->len);
        names[count][t->len] = '\0';
        count++;
    }
    size_t params = count;
    int *marked = calloc(file->kid_count + 1, sizeof *marked);
    int ok = 1, changed = 1;
    while (changed) {                        // struct List uses Type, then
        changed = 0;                         // whatever uses List, ...
        for (size_t i = 0; i < file->kid_count; i++) {
            node_t *n = file->kids[i];
            if (marked[i] || (n->kind != NODE_FUNC && n->kind != NODE_DECL &&
                              n->kind != NODE_GENERIC_DEF)) {
                continue;
            }
            if (!uses_name(p, n, names, count)) continue;
            marked[i] = 1;
            changed = 1;
            size_t s = n->kind == NODE_DECL ? struct_defined(p, n) : NO_TOKEN;
            if (n->kind == NODE_DECL && is_typedef_decl(p, n)) s = n->names[0];
            if (s != NO_TOKEN && count < 64) {
                const token_t *t = &p->toks[s];
                names[count] = malloc(t->len + 1);
                memcpy(names[count], t->start, t->len);
                names[count][t->len] = '\0';
                count++;
            }
        }
    }
    for (size_t i = 0; ok && i < file->kid_count; i++) {
        node_t *n = file->kids[i];
        if (!marked[i]) continue;
        int is_struct = n->kind == NODE_DECL && struct_defined(p, n) != NO_TOKEN &&
                        n->name_count == 0;
        for (size_t k = n->first; is_struct && k <= n->last; k++) {
            if (is_name(&p->toks[k], "typedef")) is_struct = 0;
        }
        if (n->kind == NODE_DECL && is_typedef_decl(p, n)) is_struct = 1;   // typedef T List[..];
        if (n->kind == NODE_GENERIC_DEF) {
            error_at(p, n->first, "a [ ] generic in a #generic module can't "
                     "use its #generic types yet");
            ok = 0;
        } else if (n->kind == NODE_DECL && !is_struct) {
            error_at(p, n->first, "only functions, structs and typedefs (of "
                     "one name) can use a #generic type (not a variable or a "
                     "prototype)");
            ok = 0;
        } else {
            node_t *g = new_node(NODE_GENERIC_DEF, n->first, n->last);
            for (size_t k = 0; k < line->name_count; k++) add_name(g, line->names[k]);
            if (line->type_default) {                // the defaults too
                size_t c = line->name_count;
                g->type_default = malloc(c * sizeof *g->type_default);
                g->type_default_end = malloc(c * sizeof *g->type_default_end);
                if (!g->type_default || !g->type_default_end) {
                    fprintf(stderr, "clc: out of memory\n");
                    exit(1);
                }
                memcpy(g->type_default, line->type_default, c * sizeof *g->type_default);
                memcpy(g->type_default_end, line->type_default_end,
                       c * sizeof *g->type_default_end);
            }
            g->module_generic = 1;
            g->static_block = n->static_block;
            add_kid(g, n);
            file->kids[i] = g;
        }
    }
    (void)params;
    for (size_t k = 0; k < count; k++) free(names[k]);
    free(marked);
    return ok;
}
#line 1343 "src/parser.c-l"
// #generic Type, Other   (right after #module; the line ends it)
static node_t *parse_generic_line(parser_t *p, size_t *pos, const node_t *file) {
    size_t i = *pos;
    unsigned line = p->toks[i].line;
    if (file->kid_count != 1 || file->kids[0]->kind != NODE_MODULE) {
        error_at(p, i, "#generic must come right after #module");
        return NULL;
    }
    node_t *n = new_node(NODE_GENERIC_LINE, i, i);
    size_t k = i + 1;
    for (;;) {
        if (p->toks[k].kind != TOK_NAME || p->toks[k].line != line) {
            error_at(p, k, "expected a type name after #generic");
            node_free(n);
            return NULL;
        }
        add_name(n, k);
        add_param_typedef(p, k);             // Type is a type in the file
        n->last = k;
        size_t first = NO_TOKEN, end = NO_TOKEN;
        if (is_punct(&p->toks[k + 1], "=") && p->toks[k + 1].line == line) {
            // Hash = [K]hash.of: its default, up to a , outside brackets
            first = k + 2;
            int depth = 0;
            size_t e = first;
            while (p->toks[e].kind != TOK_EOF && p->toks[e].line == line &&
                   !(depth == 0 && is_punct(&p->toks[e], ","))) {
                if (is_open(&p->toks[e])) depth++;
                else if (is_close(&p->toks[e])) depth--;
                e++;
            }
            if (e == first) {
                error_at(p, k + 1, "expected a default type after =");
                node_free(n);
                return NULL;
            }
            end = e;
            n->last = e - 1;
        } else if (n->type_default) {
            error_at(p, k, "this type name needs a default too: the ones after "
                     "a default must have one (like a function's)");
            node_free(n);
            return NULL;
        }
        if (first != NO_TOKEN && !n->type_default) {
            n->type_default = malloc(64 * sizeof *n->type_default);
            n->type_default_end = malloc(64 * sizeof *n->type_default_end);
            if (!n->type_default || !n->type_default_end) {
                fprintf(stderr, "clc: out of memory\n");
                exit(1);
            }
            for (size_t j = 0; j < 64; j++) n->type_default[j] = NO_TOKEN;
        }
        if (n->name_count > 64) {
            error_at(p, k, "too many type names after #generic");
            node_free(n);
            return NULL;
        }
        if (n->type_default) {
            n->type_default[n->name_count - 1] = first;
            n->type_default_end[n->name_count - 1] = end;
        }
        size_t after = n->last + 1;
        if (!is_punct(&p->toks[after], ",") || p->toks[after].line != line) break;
        k = after + 1;
    }
    const token_t *after = &p->toks[n->last + 1];
    if (after->kind != TOK_EOF && after->line == line) {
        error_tok(p, n->last + 1, "nothing else can be on a #generic line, "
                  "found ", "");
        node_free(n);
        return NULL;
    }
    *pos = n->last + 1;
    return n;
}
#line 1420 "src/parser.c-l"
// #import (
//     vec
//     bitset as bs
// )
// One import node per line (as if each had its own #import). The #import,
// ( and ) are not part of any node. Returns 0 on error.
static int parse_import_group(parser_t *p, node_t *file, size_t *pos) {
    size_t open = *pos + 1;
    // never closed? (a group has no ( { ; inside: int main(void) { ...
    // after it means the ) is missing)
    for (size_t k = open + 1;; k++) {
        const token_t *t = &p->toks[k];
        if (is_punct(t, ")")) break;
        if (t->kind == TOK_EOF || is_punct(t, "(") || is_punct(t, "{") ||
            is_punct(t, ";")) {
            error_at(p, open, "this #import ( is never closed with )");
            return 0;
        }
    }
    size_t i = open + 1;
    unsigned prev_line = p->toks[open].line;
    int first = 1;
    while (!is_punct(&p->toks[i], ")")) {
        const token_t *t = &p->toks[i];
        if (t->kind == TOK_EOF) {
            error_at(p, open, "this #import ( is never closed with )");
            return 0;
        }
        if (t->kind != TOK_NAME) {
            error_tok(p, i, "expected a module name in #import ( ... ), "
                      "found ", "");
            return 0;
        }
        if (!first && t->line == prev_line) {
            error_at(p, i, "one module per line in #import ( ... )");
            return 0;
        }
        size_t name = parse_path(p, i);              // net/http
        if (name == NO_TOKEN) return 0;
        size_t last = name;
        size_t alias = NO_TOKEN;
        if (is_name(&p->toks[name + 1], "as") && p->toks[name + 1].line == t->line) {
            if (p->toks[name + 2].kind != TOK_NAME || p->toks[name + 2].line != t->line) {
                error_at(p, name + 1, "expected a name after as");
                return 0;
            }
            alias = last = name + 2;
        }
        node_t *n = new_node(NODE_IMPORT, i, last);
        n->name = name;
        if (alias != NO_TOKEN) add_name(n, alias);
        add_kid(file, n);
        prev_line = t->line;
        first = 0;
        i = last + 1;
    }
    const token_t *after = &p->toks[i + 1];
    if (after->kind != TOK_EOF && after->line == p->toks[i].line) {
        char msg[120];
        snprintf(msg, sizeof msg, "nothing else can be on the line of "
                 "#import's ) (found '%.*s')", (int)after->len, after->start);
        error_at(p, i + 1, msg);
        return 0;
    }
    *pos = i + 1;
    return 1;
}
#line 1488 "src/parser.c-l"
node_t *parse(const char *path, const token_list_t *tokens,
              const char *const *types, size_t type_count) {
    parser_t p = {0};
    p.path = path;
    p.toks = tokens->items;
    p.extra_types = types;
    p.extra_type_count = type_count;

    size_t last = tokens->count - 1;   // the EOF token
    node_t *file = new_node(NODE_FILE, 0, last);

    size_t pos = 0;
    int extern_c = 0;          // open  extern "C" {  blocks
    int in_static = 0;         // inside  static { ... }
    size_t static_at = 0;      // its "static" token
    while (p.toks[pos].kind != TOK_EOF) {
        if (p.toks[pos].kind == TOK_DIRECTIVE) {
            pos++;
            continue;
        }
        // extern "C" { ... }  (for C++, in headers inside #ifdef
        // __cplusplus): clc doesn't run #ifdef, so it skips the wrapper
        if (is_name(&p.toks[pos], "extern") && p.toks[pos + 1].kind == TOK_STRING &&
            is_punct(&p.toks[pos + 2], "{")) {
            extern_c++;
            pos += 3;
            continue;
        }
        if (extern_c > 0 && is_punct(&p.toks[pos], "}")) {
            extern_c--;
            pos++;
            continue;
        }
        // static { ... }: everything inside is static (private to a module).
        // The items stay top-level items, marked static_block.
        if (is_name(&p.toks[pos], "static") && is_punct(&p.toks[pos + 1], "{")) {
            if (in_static) {
                error_at(&p, pos, "a static { } block can't be inside another one");
                node_free(file);
                free(p.typedefs);
    free(p.param_typedef);
                free(p.generic_structs);
                return NULL;
            }
            add_kid(file, new_node(NODE_STATIC_MARK, pos, pos + 1));
            in_static = 1;
            static_at = pos;
            pos += 2;
            continue;
        }
        // static #macro NAME ... (or static #define): that one macro is
        // private to the module. A mark of just the word static.
        if (is_name(&p.toks[pos], "static") && is_define(&p.toks[pos + 1])) {
            add_kid(file, new_node(NODE_STATIC_MARK, pos, pos));
            pos++;
            continue;
        }
        if (in_static && is_punct(&p.toks[pos], "}")) {
            // }  or  };  (a ; after it is fine too, and is left out)
            size_t last = is_punct(&p.toks[pos + 1], ";") ? pos + 1 : pos;
            add_kid(file, new_node(NODE_STATIC_MARK, pos, last));
            in_static = 0;
            pos = last + 1;
            continue;
        }
        node_t *item;
        if (is_punct(&p.toks[pos], "[") && !is_punct(&p.toks[pos + 1], "[") &&
            (generic_header(&p, pos) || !generic_struct_use(&p, pos))) {
            item = parse_generic(&p, &pos);         // [T] ...  ([[ is C23)
        } else if (tok_is_hash(&p.toks[pos], "import") &&
                   is_punct(&p.toks[pos + 1], "(")) {
            if (!parse_import_group(&p, file, &pos)) {
                node_free(file);
                free(p.typedefs);
    free(p.param_typedef);
                free(p.generic_structs);
                return NULL;
            }
            continue;
        } else if (tok_is_hash(&p.toks[pos], "import")) {
            item = parse_import(&p, &pos, NODE_IMPORT);
        } else if (tok_is_hash(&p.toks[pos], "generic")) {
            item = parse_generic_line(&p, &pos, file);
        } else if (tok_is_hash(&p.toks[pos], "module")) {
            if (file->kid_count > 0) {
                error_at(&p, pos, "#module must come before everything "
                         "else in the file");
                node_free(file);
                free(p.typedefs);
    free(p.param_typedef);
                free(p.generic_structs);
                return NULL;
            }
            item = parse_import(&p, &pos, NODE_MODULE);
        } else {
            item = parse_decl(&p, &pos, 1);
        }
        if (!item && quiet_errors > 0) {
            // Reading a C header just to learn its types: skip the one
            // declaration that can't be read (up to its ;) and go on.
            size_t stop = find_stop(&p, pos, ";", NULL);
            if (stop == NO_TOKEN || p.toks[stop].kind == TOK_EOF) break;
            pos = stop + 1;
            continue;
        }
        if (!item) {
            node_free(file);
            free(p.typedefs);
    free(p.param_typedef);
            free(p.generic_structs);
            return NULL;
        }
        item->static_block = in_static;
        add_kid(file, item);
    }

    if (in_static && quiet_errors == 0) {
        error_at(&p, static_at, "this static { block is never closed with }");
        node_free(file);
        free(p.typedefs);
    free(p.param_typedef);
        free(p.generic_structs);
        return NULL;
    }
    // #generic Type: its functions and structs that use Type are generic
    if (file->kid_count > 1 && file->kids[1]->kind == NODE_GENERIC_LINE &&
        !wrap_generic_items(&p, file, file->kids[1])) {
        node_free(file);
        free(p.typedefs);
    free(p.param_typedef);
        free(p.generic_structs);
        return NULL;
    }
    free(p.typedefs);
    free(p.param_typedef);
    free(p.generic_structs);
    return file;
}
#line 1627 "src/parser.c-l"
void node_free(node_t *n) {
    if (!n) return;
    for (size_t i = 0; i < n->kid_count; i++) node_free(n->kids[i]);
    if (n->defaults) {
        for (size_t i = 0; i < n->param_count; i++) node_free(n->defaults[i]);
    }
    free(n->defaults);
    free(n->type_default);
    free(n->type_default_end);
    free(n->kids);
    free(n->names);
    free(n);
}
#line 1641 "src/parser.c-l"
// ------------------------------------------------------------------
// Printing (clc -ast)
// ------------------------------------------------------------------

static const char *node_kind_name(node_kind_t kind) {
    switch (kind) {
    case NODE_FILE:         return "file";
    case NODE_FUNC:         return "function";
    case NODE_IMPORT:       return "import";
    case NODE_MODULE:       return "module";
    case NODE_GENERIC_DEF:  return "generic";
    case NODE_GENERIC_LINE: return "#generic";
    case NODE_STATIC_MARK:  return "static-block";
    case NODE_INSTANCE:     return "instance";
    case NODE_DECL:         return "decl";
    case NODE_BLOCK:        return "block";
    case NODE_EMPTY:        return "empty";
    case NODE_IF:           return "if";
    case NODE_WHILE:        return "while";
    case NODE_DO:           return "do";
    case NODE_FOR:          return "for";
    case NODE_SWITCH:       return "switch";
    case NODE_CASE:         return "case";
    case NODE_DEFAULT:      return "default";
    case NODE_LABEL:        return "label";
    case NODE_RETURN:       return "return";
    case NODE_BREAK:        return "break";
    case NODE_CONTINUE:     return "continue";
    case NODE_GOTO:         return "goto";
    case NODE_DEFER:        return "defer";
    case NODE_NAME:         return "name";
    case NODE_NUMBER:       return "number";
    case NODE_STRING:       return "string";
    case NODE_CHAR:         return "char";
    case NODE_PAREN:        return "paren";
    case NODE_UNARY:        return "unary";
    case NODE_POSTFIX:      return "postfix";
    case NODE_BINARY:       return "binary";
    case NODE_TERNARY:      return "ternary";
    case NODE_CALL:         return "call";
    case NODE_INDEX:        return "index";
    case NODE_SLICE:        return "slice";
    case NODE_MEMBER:       return "member";
    case NODE_CAST:         return "cast";
    case NODE_SIZEOF:       return "sizeof";
    case NODE_TYPE:         return "type";
    case NODE_COMPOUND:     return "compound-literal";
    case NODE_INIT_LIST:    return "init-list";
    case NODE_DESIGNATED:   return "designated";
    case NODE_STMT_EXPR:    return "statement-expr";
    case NODE_GENERIC:      return "_Generic";
    case NODE_GENERIC_CASE: return "generic-case";
    }
    return "?";
}
#line 1697 "src/parser.c-l"
static int is_expr_kind(node_kind_t kind) {
    return kind >= NODE_NAME;
}
#line 1701 "src/parser.c-l"
static void print_token(const token_list_t *tokens, size_t i) {
    const token_t *t = &tokens->items[i];
    printf(" %.*s", (int)t->len, t->start);
}
#line 1706 "src/parser.c-l"
// Prints the tokens first..last with one space between them, cut off
// with "..." after about 50 characters.
static void print_text(const token_list_t *tokens, size_t first, size_t last) {
    size_t printed = 0;
    printf(" ");
    for (size_t i = first; i <= last; i++) {
        const token_t *t = &tokens->items[i];
        if (printed + t->len > 50) {
            printf(" ...");
            return;
        }
        printf(" %.*s", (int)t->len, t->start);
        printed += t->len + 1;
    }
}
#line 1722 "src/parser.c-l"
static void print_node(const node_t *n, const token_list_t *tokens,
                       int depth) {
    printf("%*s", depth * 2, "");

    // sizeof / _Alignof: print the word that was used
    if (n->kind == NODE_SIZEOF) {
        printf("%.*s", (int)tokens->items[n->op].len, tokens->items[n->op].start);
    } else {
        printf("%s", node_kind_name(n->kind));
    }

    switch (n->kind) {
    case NODE_UNARY:
    case NODE_POSTFIX:
    case NODE_BINARY:
    case NODE_MEMBER:
        print_token(tokens, n->op);
        break;
    case NODE_DECL:
    case NODE_NAME:
    case NODE_NUMBER:
    case NODE_STRING:
    case NODE_CHAR:
    case NODE_TYPE:
        print_text(tokens, n->first, n->last);
        break;
    case NODE_DESIGNATED:
        print_text(tokens, n->first, n->op - 1);
        break;
    default:
        break;
    }

    if (n->name != NO_TOKEN) print_token(tokens, n->name);
    if (n->static_block) printf("  [in static block]");

    if (n->kind == NODE_IMPORT && n->name_count) {
        printf(" as");
        print_token(tokens, n->names[0]);
    }

    // declares: a, b   /   params: x, y
    if (n->name_count && n->kind != NODE_IMPORT) {
        printf("  [%s:", n->kind == NODE_FUNC ? "params" :
                         n->kind == NODE_GENERIC_DEF ||
                         n->kind == NODE_GENERIC_LINE ? "types" : "declares");
        for (size_t i = 0; i < n->name_count; i++) {
            print_token(tokens, n->names[i]);
            if (i + 1 < n->name_count) printf(",");
        }
        printf("]");
    }

    // default values: [defaults: #2 = 8]  (parameter 2's value is 8)
    if (n->defaults) {
        printf("  [defaults:");
        int first = 1;
        for (size_t i = 0; i < n->param_count; i++) {
            if (!n->defaults[i]) continue;
            printf("%s #%zu =", first ? "" : ",", i + 1);
            print_text(tokens, n->defaults[i]->first, n->defaults[i]->last);
            first = 0;
        }
        printf("]");
    }

    // Line numbers for statements; expressions are inside one anyway.
    if (n->kind != NODE_FILE && !is_expr_kind(n->kind)) {
        unsigned first = tokens->items[n->first].line;
        unsigned last = tokens->items[n->last].line;
        if (first == last) printf("  (line %u)", first);
        else printf("  (lines %u-%u)", first, last);
    }
    printf("\n");

    for (size_t i = 0; i < n->kid_count; i++) {
        print_node(n->kids[i], tokens, depth + 1);
    }
}
#line 1802 "src/parser.c-l"
void node_print(const node_t *n, const token_list_t *tokens) {
    print_node(n, tokens, 0);
}
