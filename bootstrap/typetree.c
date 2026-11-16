#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>

#line 1 "src/typetree.c-l"
// The type tree: reading declarations into it and printing it as C.
// See typetree.h.

#include "typetree.h"
#line 6 "src/typetree.c-l"
#include <stdio.h>
#line 7 "src/typetree.c-l"
#include <stdlib.h>
#line 8 "src/typetree.c-l"
#include <string.h>
#line 10 "src/typetree.c-l"
#include "generics.h"
#line 69 "src/typetree.c-l"
#define COUNT(a) (sizeof(a) / sizeof(a)[0])
#line 715 "src/typetree.c-l"
// ------------------------------------------------------------------
// The printer
// ------------------------------------------------------------------

// (only inside the printer) writing a type that is before the name:
// the int[..] of int[..] f(void)
#define TY_IN_PREFIX 256
#line 722 "src/typetree.c-l"
// (only inside the printer) storage words without inline
#define TY_NO_INLINE 512
#line 724 "src/typetree.c-l"
// (only inside the printer, TY_EMIT) parameters without their names: a
// function type inside another type
#define TY_NO_NAMES 1024

#line 149 "src/typetree.c-l"
// ------------------------------------------------------------------
// The reader
// ------------------------------------------------------------------

typedef struct {
    const cl_file_t *f;
    const token_t *toks;
    const node_t *generic;   // its type names are types (T), or NULL
    int failed;              // something clc can't read
} reader_t;
#line 205 "src/typetree.c-l"
// Where a declarator is read, which decides what a ( with no name
// before it is: the declarator in ( ), or a function's parameters.
enum {
    D_ABSTRACT,   // no name: a cast, sizeof, a type in [ ]
    D_NAMED,      // a declaration, a field
    D_EITHER,     // a parameter: int (*cmp)(int), int (int)
};
#line 16 "src/typetree.c-l"
static void *alloc(size_t size);
#line 25 "src/typetree.c-l"
static int is_punct(const token_t *t, const char *text);
#line 29 "src/typetree.c-l"
static int is_name(const token_t *t, const char *text);
#line 33 "src/typetree.c-l"
static int is_open(const token_t *t);
#line 37 "src/typetree.c-l"
static int is_close(const token_t *t);
#line 43 "src/typetree.c-l"
static size_t match(const token_t *toks, size_t open, size_t end);
#line 53 "src/typetree.c-l"
static size_t next_comma(const token_t *toks, size_t i, size_t end);
#line 61 "src/typetree.c-l"
static int word_in(const token_t *t, const char *const *list, size_t n);
#line 72 "src/typetree.c-l"
static unsigned storage_flag(const token_t *t);
#line 87 "src/typetree.c-l"
static unsigned qual_flag(const token_t *t);
#line 99 "src/typetree.c-l"
static int is_attr_word(const token_t *t);
#line 108 "src/typetree.c-l"
static int is_typeof_word(const token_t *t);
#line 116 "src/typetree.c-l"
static int is_builtin(const token_t *t);
#line 125 "src/typetree.c-l"
static size_t skip_attr(const token_t *toks, size_t i, size_t end);
#line 140 "src/typetree.c-l"
static int is_bracket(const token_t *toks, size_t i, size_t end);
#line 144 "src/typetree.c-l"
static int is_word_char(char c);
#line 160 "src/typetree.c-l"
static type_t *new_type(const reader_t *r, type_kind_t kind);
#line 171 "src/typetree.c-l"
static type_t *copy_type(const type_t *from);
#line 177 "src/typetree.c-l"
static type_t *made(type_kind_t kind, const type_t *elem);
#line 188 "src/typetree.c-l"
type_t *ty_base(base_t b);
#line 194 "src/typetree.c-l"
type_t *ty_named(base_t b, const char *name);
#line 200 "src/typetree.c-l"
type_t *ty_pointer(const type_t *elem);
#line 201 "src/typetree.c-l"
type_t *ty_array(const type_t *elem);
#line 202 "src/typetree.c-l"
type_t *ty_slice(const type_t *elem);
#line 203 "src/typetree.c-l"
type_t *ty_copy(const type_t *t);
#line 213 "src/typetree.c-l"
static int read_one(reader_t *r, size_t first, size_t end, int ctx,
                    ty_name_t *out);
#line 217 "src/typetree.c-l"
static int type_param(const reader_t *r, const token_t *t);
#line 229 "src/typetree.c-l"
int ty_value_start(const token_t *t);
#line 235 "src/typetree.c-l"
type_t *ty_value(const cl_file_t *f, size_t first, size_t end);
#line 245 "src/typetree.c-l"
static void read_args(reader_t *r, size_t open, size_t close, type_t *base);
#line 287 "src/typetree.c-l"
void ty_value_text(const type_t *t, int c_names, strbuf_t *b);
#line 305 "src/typetree.c-l"
static size_t read_specs(reader_t *r, size_t first, size_t end, type_t *base,
                         unsigned *storage);
#line 399 "src/typetree.c-l"
static size_t skip_quals(const reader_t *r, size_t i, size_t end,
                         unsigned *quals);
#line 416 "src/typetree.c-l"
static int is_nested(const reader_t *r, size_t i, size_t end, int ctx);
#line 431 "src/typetree.c-l"
static type_t *read_params(reader_t *r, size_t open, size_t close);
#line 470 "src/typetree.c-l"
static type_t *read_prefix(reader_t *r, size_t i, size_t end, type_t *base,
                           size_t *after);
#line 523 "src/typetree.c-l"
static type_t *read_declarator(reader_t *r, size_t *pos, size_t end,
                               type_t *base, int ctx, size_t *name);
#line 591 "src/typetree.c-l"
static int read_tail(const reader_t *r, ty_name_t *n, size_t end);
#line 610 "src/typetree.c-l"
static int read_one(reader_t *r, size_t first, size_t end, int ctx,
                    ty_name_t *out);
#line 629 "src/typetree.c-l"
int ty_read_param(const cl_file_t *f, const node_t *generic, size_t first,
                  size_t end, ty_name_t *out);
#line 635 "src/typetree.c-l"
type_t *ty_read_type(const cl_file_t *f, const node_t *generic, size_t first,
                     size_t end);
#line 643 "src/typetree.c-l"
int ty_read_decl(const cl_file_t *f, const node_t *generic, size_t first,
                 size_t end, ty_decl_t *out);
#line 689 "src/typetree.c-l"
void ty_decl_free(ty_decl_t *d);
#line 695 "src/typetree.c-l"
int ty_next_field(const cl_file_t *f, size_t *pos, size_t *first, size_t *end);
#line 731 "src/typetree.c-l"
void ty_set_writer(ty_writer_fn *fn, void *ctx);
#line 736 "src/typetree.c-l"
static void print_type(const type_t *t, const char *name, int flags,
                       strbuf_t *out);
#line 738 "src/typetree.c-l"
static void meant_leaf(const type_t *t, int flags, strbuf_t *b);
#line 744 "src/typetree.c-l"
static const char *token_text(const cl_file_t *f, size_t i, int flags,
                              size_t *len);
#line 766 "src/typetree.c-l"
static void add_tokens(strbuf_t *b, const cl_file_t *f, size_t first,
                       size_t end, int flags);
#line 783 "src/typetree.c-l"
static void add_quals(strbuf_t *b, unsigned quals);
#line 791 "src/typetree.c-l"
static void add_storage_words(strbuf_t *b, const type_t *t, int flags);
#line 810 "src/typetree.c-l"
static void add_type_words(strbuf_t *b, const type_t *t, int flags);
#line 832 "src/typetree.c-l"
static const type_t *base_of(const type_t *t);
#line 839 "src/typetree.c-l"
static char *version_name(const type_t *t);
#line 857 "src/typetree.c-l"
static const node_t *generic_at(const cl_file_t *g, size_t tok);
#line 865 "src/typetree.c-l"
static int is_tag_word(const token_t *t);
#line 870 "src/typetree.c-l"
static void meant_leaf(const type_t *t, int flags, strbuf_t *b);
#line 987 "src/typetree.c-l"
static void leaf_text(const type_t *t, int flags, strbuf_t *b);
#line 1050 "src/typetree.c-l"
static void add_leaf(const type_t *t, int flags, strbuf_t *out);
#line 1058 "src/typetree.c-l"
static void wrap(strbuf_t *d, const char *before, const char *after);
#line 1067 "src/typetree.c-l"
static const type_t *add_declarator(const type_t *t, strbuf_t *d, int *flagp);
#line 1068 "src/typetree.c-l"
static void add_with_leaf(const type_t *leaf, const strbuf_t *d, int flags,
                          strbuf_t *out);
#line 1072 "src/typetree.c-l"
static void add_tail(const cl_file_t *f, const ty_name_t *n, int flags,
                     strbuf_t *out);
#line 1084 "src/typetree.c-l"
static void add_params(const type_t *t, strbuf_t *d, int flags);
#line 1118 "src/typetree.c-l"
static int is_leaf(const type_t *t, int flags);
#line 1132 "src/typetree.c-l"
static const type_t *add_declarator(const type_t *t, strbuf_t *d, int *flagp);
#line 1196 "src/typetree.c-l"
static void add_with_leaf(const type_t *leaf, const strbuf_t *d, int flags,
                          strbuf_t *out);
#line 1205 "src/typetree.c-l"
static void print_type(const type_t *t, const char *name, int flags,
                       strbuf_t *out);
#line 1214 "src/typetree.c-l"
static int print_flags(int flags);
#line 1220 "src/typetree.c-l"
void ty_print(const type_t *t, const char *name, int flags, strbuf_t *out);
#line 1224 "src/typetree.c-l"
void ty_print_parts(const type_t *t, const char *name, int flags,
                    strbuf_t *leaf, strbuf_t *declarator);
#line 1232 "src/typetree.c-l"
void ty_storage_words(const type_t *base, int no_inline, strbuf_t *out);
#line 1238 "src/typetree.c-l"
void ty_print_decl(const ty_decl_t *d, strbuf_t *out);
#line 1261 "src/typetree.c-l"
void ty_describe(const type_t *t, strbuf_t *out);
#line 1305 "src/typetree.c-l"
int ty_is_clike(const type_t *t);
#line 728 "src/typetree.c-l"
static ty_writer_fn *writer;
#line 729 "src/typetree.c-l"
static void *writer_ctx;
#line 12 "src/typetree.c-l"
// ------------------------------------------------------------------
// Small helpers
// ------------------------------------------------------------------

static void *alloc(size_t size) {
    void *p = calloc(1, size);
    if (!p) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    return p;
}
#line 25 "src/typetree.c-l"
static int is_punct(const token_t *t, const char *text) {
    return t->kind == TOK_PUNCT && tok_is(t, text);
}
#line 29 "src/typetree.c-l"
static int is_name(const token_t *t, const char *text) {
    return t->kind == TOK_NAME && tok_is(t, text);
}
#line 33 "src/typetree.c-l"
static int is_open(const token_t *t) {
    return is_punct(t, "(") || is_punct(t, "[") || is_punct(t, "{");
}
#line 37 "src/typetree.c-l"
static int is_close(const token_t *t) {
    return is_punct(t, ")") || is_punct(t, "]") || is_punct(t, "}");
}
#line 41 "src/typetree.c-l"
// The token closing the ( [ { at `open`, or `end` if it is not closed
// before end.
static size_t match(const token_t *toks, size_t open, size_t end) {
    int depth = 0;
    for (size_t i = open; i < end; i++) {
        if (is_open(&toks[i])) depth++;
        else if (is_close(&toks[i]) && --depth == 0) return i;
    }
    return end;
}
#line 52 "src/typetree.c-l"
// The next , outside brackets in toks[i .. end - 1], or `end`.
static size_t next_comma(const token_t *toks, size_t i, size_t end) {
    for (; i < end; i++) {
        if (is_punct(&toks[i], ",")) return i;
        if (is_open(&toks[i])) i = match(toks, i, end);
    }
    return end;
}
#line 61 "src/typetree.c-l"
static int word_in(const token_t *t, const char *const *list, size_t n) {
    if (t->kind != TOK_NAME) return 0;
    for (size_t i = 0; i < n; i++) {
        if (tok_is(t, list[i])) return 1;
    }
    return 0;
}
#line 71 "src/typetree.c-l"
// static, typedef, inline, ...: TS_..., or 0 if t is none of them.
static unsigned storage_flag(const token_t *t) {
    static const char *const other[] = {
        "auto", "register", "_Thread_local", "thread_local", "_Noreturn",
        "constexpr", "__extension__",
    };
    static const char *const inlines[] = {"inline", "__inline", "__inline__"};
    if (is_name(t, "typedef")) return TS_TYPEDEF;
    if (is_name(t, "extern")) return TS_EXTERN;
    if (is_name(t, "static")) return TS_STATIC;
    if (word_in(t, inlines, (sizeof(inlines) / sizeof(inlines)[0]))) return TS_INLINE;
    if (word_in(t, other, (sizeof(other) / sizeof(other)[0]))) return TS_OTHER;
    return 0;
}
#line 86 "src/typetree.c-l"
// const, volatile, restrict, _Atomic: TQ_..., or 0.
static unsigned qual_flag(const token_t *t) {
    static const char *const consts[] = {"const", "__const", "__const__"};
    static const char *const volatiles[] = {"volatile", "__volatile", "__volatile__"};
    static const char *const restricts[] = {"restrict", "__restrict", "__restrict__"};
    if (word_in(t, consts, (sizeof(consts) / sizeof(consts)[0]))) return TQ_CONST;
    if (word_in(t, volatiles, (sizeof(volatiles) / sizeof(volatiles)[0]))) return TQ_VOLATILE;
    if (word_in(t, restricts, (sizeof(restricts) / sizeof(restricts)[0]))) return TQ_RESTRICT;
    if (is_name(t, "_Atomic")) return TQ_ATOMIC;
    return 0;
}
#line 98 "src/typetree.c-l"
// Words with ( ... ) after them that are not part of the type.
static int is_attr_word(const token_t *t) {
    static const char *const words[] = {
        "__attribute__", "__attribute", "__declspec", "_Alignas", "alignas",
        "__asm__", "__asm", "asm",
    };
    return word_in(t, words, (sizeof(words) / sizeof(words)[0]));
}
#line 107 "src/typetree.c-l"
// Words with ( ... ) after them that are a type: typeof(x).
static int is_typeof_word(const token_t *t) {
    static const char *const words[] = {
        "typeof", "__typeof__", "__typeof", "typeof_unqual", "_Atomic",
        "_BitInt",
    };
    return word_in(t, words, (sizeof(words) / sizeof(words)[0]));
}
#line 116 "src/typetree.c-l"
static int is_builtin(const token_t *t) {
    static const char *const more[] = {
        "_Complex", "_Imaginary", "__int128", "__signed__", "__signed",
    };
    return is_builtin_word(t) || word_in(t, more, (sizeof(more) / sizeof(more)[0]));
}
#line 123 "src/typetree.c-l"
// An attribute at i: __attribute__((...)) or [[...]]. Returns the token
// after it, or i if there is none.
static size_t skip_attr(const token_t *toks, size_t i, size_t end) {
    if (i + 1 < end && is_attr_word(&toks[i]) && is_punct(&toks[i + 1], "(")) {
        size_t close = match(toks, i + 1, end);
        return close < end ? close + 1 : end;
    }
    // [[nodiscard]]: the inner ] is right before the outer one (not so
    // in [[int]pair]pair, a generic struct of a generic struct)
    if (i + 1 < end && is_punct(&toks[i], "[") && is_punct(&toks[i + 1], "[")) {
        size_t close = match(toks, i, end);
        if (close < end && match(toks, i + 1, end) == close - 1) return close + 1;
    }
    return i;
}
#line 139 "src/typetree.c-l"
// Does an array's [3] or a slice's [..] start at i (not an attribute)?
static int is_bracket(const token_t *toks, size_t i, size_t end) {
    return i < end && is_punct(&toks[i], "[") && skip_attr(toks, i, end) == i;
}
#line 144 "src/typetree.c-l"
static int is_word_char(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_';
}
#line 160 "src/typetree.c-l"
static type_t *new_type(const reader_t *r, type_kind_t kind) {
    type_t *t = alloc(sizeof *t);
    t->kind = kind;
    t->file = r->f;
    t->name = NO_TOKEN;
    t->body = NO_TOKEN;
    t->open = NO_TOKEN;
    t->def_tok = NO_TOKEN;
    return t;
}
#line 171 "src/typetree.c-l"
static type_t *copy_type(const type_t *from) {
    type_t *t = alloc(sizeof *t);
    *t = *from;
    return t;
}
#line 177 "src/typetree.c-l"
static type_t *made(type_kind_t kind, const type_t *elem) {
    type_t *t = alloc(sizeof *t);
    t->kind = kind;
    t->elem = (type_t *)elem;        // (trees are not changed once made)
    t->name = NO_TOKEN;
    t->body = NO_TOKEN;
    t->open = NO_TOKEN;
    t->def_tok = NO_TOKEN;
    return t;
}
#line 188 "src/typetree.c-l"
type_t *ty_base(base_t b) {
    type_t *t = made(TY_BASE, NULL);
    t->base = b;
    return t;
}
#line 194 "src/typetree.c-l"
type_t *ty_named(base_t b, const char *name) {
    type_t *t = ty_base(b);
    t->text = name;
    return t;
}
#line 200 "src/typetree.c-l"
type_t *ty_pointer(const type_t *elem) { return made(TY_POINTER, elem); }
#line 201 "src/typetree.c-l"
type_t *ty_array(const type_t *elem) { return made(TY_ARRAY, elem); }
#line 202 "src/typetree.c-l"
type_t *ty_slice(const type_t *elem) { return made(TY_SLICE, elem); }
#line 203 "src/typetree.c-l"
type_t *ty_copy(const type_t *t) { return copy_type(t); }
#line 216 "src/typetree.c-l"
// Which of the generic's type names token t is (T), or -1.
static int type_param(const reader_t *r, const token_t *t) {
    const node_t *g = r->generic;
    for (size_t k = 0; g && k < g->name_count; k++) {
        const token_t *n = &r->toks[g->names[k]];
        if (n->len == t->len && memcmp(n->start, t->start, t->len) == 0) {
            return (int)k;
        }
    }
    return -1;
}
#line 228 "src/typetree.c-l"
// The types in [ ] before a generic struct's name: [int, char *]record.
int ty_value_start(const token_t *t) {
    if (t->kind == TOK_NUMBER || t->kind == TOK_CHAR) return 1;
    return t->kind == TOK_PUNCT && (tok_is(t, "-") || tok_is(t, "+") || tok_is(t, "(") ||
                                    tok_is(t, "~") || tok_is(t, "!"));
}
#line 235 "src/typetree.c-l"
type_t *ty_value(const cl_file_t *f, size_t first, size_t end) {
    type_t *v = alloc(sizeof *v);
    v->kind = TY_VALUE;
    v->file = f;
    v->first = first;
    v->end = end;
    v->name = v->body = v->open = v->def_tok = NO_TOKEN;
    return v;
}
#line 245 "src/typetree.c-l"
static void read_args(reader_t *r, size_t open, size_t close, type_t *base) {
    size_t cap = 0;
    size_t a = open + 1;
    if (a == close) r->failed = 1;
    while (a < close && !r->failed) {
        size_t b = next_comma(r->toks, a, close);
        size_t name = NO_TOKEN;
        if (b > a + 2 && r->toks[a].kind == TOK_NAME && is_punct(&r->toks[a + 1], "=")) {
            name = a;                            // shrink = 4
            a += 2;
        }
        type_t *t;
        if (ty_value_start(&r->toks[a])) {
            t = ty_value(r->f, a, b);            // 4, -1, (1 << 10)
        } else {
            ty_name_t arg;
            if (!read_one(r, a, b, D_ABSTRACT, &arg)) return;
            t = arg.type;
        }
        if (base->arg_count == cap) {
            cap = cap ? cap * 2 : 4;
            base->args = realloc(base->args, cap * sizeof *base->args);
            base->arg_names = realloc(base->arg_names, cap * sizeof *base->arg_names);
            if (!base->args || !base->arg_names) {
                fprintf(stderr, "clc: out of memory\n");
                exit(1);
            }
        }
        base->arg_names[base->arg_count] = name;
        base->args[base->arg_count++] = t;
        a = b + 1;
    }
    int named = 0;
    for (size_t k = 0; k < base->arg_count; k++) {
        if (base->arg_names[k] != NO_TOKEN) named = 1;
    }
    if (!named) {
        free(base->arg_names);
        base->arg_names = NULL;
    }
}
#line 287 "src/typetree.c-l"
void ty_value_text(const type_t *t, int c_names, strbuf_t *b) {
    const token_t *toks = t->file->tokens.items;
    for (size_t i = t->first; i < t->end; i++) {
        const char *r = c_names && t->file->replace ? t->file->replace[i] : NULL;
        int word = toks[i].kind != TOK_PUNCT;
        if (i > t->first && word && toks[i - 1].kind != TOK_PUNCT) strbuf_add_str(b, " ");
        if (r) strbuf_add_str(b, r);
        else strbuf_add(b, toks[i].start, toks[i].len);
    }
}
#line 298 "src/typetree.c-l"
// The words before the first name: static const unsigned long,
// struct point { ... }, size_t, [int]pair, T. Fills *base (a BASE,
// GENERIC or PARAM) and *storage. Returns where they end.
//
// A name is the type's name only if no type was seen before it (clc
// doesn't know every typedef: in "size_t n" n is the declared name
// because size_t came first).
static size_t read_specs(reader_t *r, size_t first, size_t end, type_t *base,
                         unsigned *storage) {
    const token_t *toks = r->toks;
    token_t words[8];        // int, unsigned, long, ...
    size_t word_count = 0;
    int have = 0;            // a type was seen
    size_t i = first;

    memset(base, 0, sizeof *base);
    base->kind = TY_BASE;
    base->file = r->f;
    base->first = first;
    base->name = NO_TOKEN;
    base->body = NO_TOKEN;
    base->open = NO_TOKEN;
    base->def_tok = NO_TOKEN;

    while (i < end) {
        const token_t *t = &toks[i];
        size_t after = skip_attr(toks, i, end);
        if (after != i) {
            i = after;
            continue;
        }
        if (!have && is_punct(t, "[")) {             // [int, char *]record
            size_t close = match(toks, i, end);
            if (close + 1 >= end || toks[close + 1].kind != TOK_NAME) break;
            base->kind = TY_GENERIC;
            base->base = T_NAMED;
            base->open = i;
            base->name = close + 1;
            read_args(r, i, close, base);
            have = 1;
            i = close + 2;
            continue;
        }
        if (t->kind != TOK_NAME) break;

        unsigned s = storage_flag(t), q = qual_flag(t);
        int paren = i + 1 < end && is_punct(&toks[i + 1], "(");
        if (s) {
            *storage |= s;
            i++;
        } else if (q && !(q == TQ_ATOMIC && paren)) {
            base->quals |= q;
            i++;
        } else if (is_builtin(t)) {
            if (word_count < (sizeof(words) / sizeof(words)[0])) words[word_count++] = *t;
            have = 1;
            i++;
        } else if (tok_is(t, "struct") || tok_is(t, "union") || tok_is(t, "enum")) {
            base->tag = tok_is(t, "struct") ? TAG_STRUCT :
                        tok_is(t, "union") ? TAG_UNION : TAG_ENUM;
            base->base = T_NAMED;
            i++;
            while (skip_attr(toks, i, end) != i) i = skip_attr(toks, i, end);
            if (i < end && toks[i].kind == TOK_NAME) base->name = i++;
            if (i < end && is_punct(&toks[i], "{")) {
                base->body = i;
                i = match(toks, i, end);
                if (i == end) r->failed = 1;
                else i++;
            }
            have = 1;
        } else if (is_typeof_word(t) && paren) {     // typeof(x)
            i = match(toks, i + 1, end);
            if (i == end) r->failed = 1;
            else i++;
            have = 1;
        } else if (have) {
            break;                                   // the declared name
        } else {
            // a type's name: size_t, point, bitset.t, or T
            int k = type_param(r, t);
            if (k >= 0) {
                base->kind = TY_PARAM;
                base->index = (size_t)k;
                base->def_file = r->f;
                base->def_tok = r->generic->names[k];
            }
            base->base = T_NAMED;
            base->name = i++;
            have = 1;
        }
    }
    if (word_count) {
        base->base = builtin_type(words, 0, word_count).base;
        if (base->kind == TY_BASE && base->tag == TAG_NONE) base->name = NO_TOKEN;
    }
    base->end = i;
    return i;
}
#line 398 "src/typetree.c-l"
// const and attributes after a *: returns where they end.
static size_t skip_quals(const reader_t *r, size_t i, size_t end,
                         unsigned *quals) {
    for (;;) {
        size_t after = skip_attr(r->toks, i, end);
        if (after != i) {
            i = after;
        } else if (i < end && qual_flag(&r->toks[i])) {
            *quals |= qual_flag(&r->toks[i]);
            i++;
        } else {
            return i;
        }
    }
}
#line 414 "src/typetree.c-l"
// Is the ( at i a declarator in ( ): (*p), (x)? Else it starts a
// function's parameters: (int a), (), (void).
static int is_nested(const reader_t *r, size_t i, size_t end, int ctx) {
    const token_t *toks = r->toks;
    if (i + 1 >= end) return 0;
    const token_t *n = &toks[i + 1];
    if (is_punct(n, "*") || is_punct(n, "(")) return 1;
    if (n->kind != TOK_NAME) return 0;                 // () ([int]pair p) (...)
    if (is_type_word(n) || is_builtin(n) || type_param(r, n) >= 0) return 0;
    if (ctx == D_NAMED) return 1;
    if (ctx == D_ABSTRACT) return 0;
    // int (cmp)(int): a name in ( ); int (size_t): a parameter
    return i + 2 < end && is_punct(&toks[i + 2], ")") &&
           std_type(n).base == T_UNKNOWN;
}
#line 430 "src/typetree.c-l"
// A function's parameters: the ( at open, closed at close.
static type_t *read_params(reader_t *r, size_t open, size_t close) {
    const token_t *toks = r->toks;
    type_t *f = new_type(r, TY_FUNC);
    f->first = open;
    f->end = close + 1;
    if (close == open + 1) return f;                             // ()
    if (close == open + 2 && is_name(&toks[open + 1], "void")) { // (void)
        f->void_params = 1;
        return f;
    }
    size_t cap = 0;
    size_t a = open + 1;
    while (a <= close && !r->failed) {
        size_t b = next_comma(toks, a, close);
        if (b == a + 1 && is_punct(&toks[a], "...")) {
            f->variadic = 1;
            a = b + 1;
            continue;
        }
        ty_name_t p;
        if (!read_one(r, a, b, D_EITHER, &p)) break;
        if (f->param_count == cap) {
            cap = cap ? cap * 2 : 4;
            f->params = realloc(f->params, cap * sizeof *f->params);
            if (!f->params) {
                fprintf(stderr, "clc: out of memory\n");
                exit(1);
            }
        }
        f->params[f->param_count++] = p;
        a = b + 1;
    }
    return f;
}
#line 466 "src/typetree.c-l"
// A type written before the name, with the base: int[..] f(void),
// const char *[..] names(void). It is there when [ comes right after the
// words (and their *). Returns the type (base, if there is none) and
// sets *after to where it ends.
static type_t *read_prefix(reader_t *r, size_t i, size_t end, type_t *base,
                           size_t *after) {
    const token_t *toks = r->toks;
    unsigned q = 0;
    size_t j = i;
    while (j < end && is_punct(&toks[j], "*")) j = skip_quals(r, j + 1, end, &q);
    *after = i;
    if (!is_bracket(toks, j, end)) return base;
    type_t *t = base;
    while (i < end && is_punct(&toks[i], "*")) {
        type_t *p = new_type(r, TY_POINTER);
        p->elem = t;
        p->first = i;
        p->end = skip_quals(r, i + 1, end, &p->quals);
        p->prefix = 1;
        i = p->end;
        t = p;
    }
    // [..][3]: the last one is nearest to the base
    type_t *list[16];
    size_t n = 0;
    while (n < (sizeof(list) / sizeof(list)[0]) && is_bracket(toks, i, end)) {
        size_t close = match(toks, i, end);
        if (close == end) {
            r->failed = 1;
            break;
        }
        int slice = close == i + 2 && is_punct(&toks[i + 1], "..");
        type_t *s = new_type(r, slice ? TY_SLICE : TY_ARRAY);
        s->first = i;
        s->end = close + 1;
        s->prefix = 1;
        list[n++] = s;
        i = close + 1;
    }
    for (size_t k = n; k-- > 0;) {
        list[k]->elem = t;
        t = list[k];
    }
    *after = i;
    return t;
}
#line 513 "src/typetree.c-l"
// A declarator from *pos (not past end), for a name of type base:
//
//     * const        pointers: nearest to the base
//     name           or ( declarator ), or nothing
//     [3] [..] (int) arrays, slices, parameters: the first is nearest
//                    to the name
//
// A ( declarator ) is read last, with all of that as its base: that is
// how int (*p)[3] is a pointer to an array. Sets *name (if there is
// one) and moves *pos to where the declarator ends.
static type_t *read_declarator(reader_t *r, size_t *pos, size_t end,
                               type_t *base, int ctx, size_t *name) {
    const token_t *toks = r->toks;
    size_t i = *pos;
    type_t *t = base;

    while (i < end && is_punct(&toks[i], "*")) {
        type_t *p = new_type(r, TY_POINTER);
        p->elem = t;
        p->first = i;
        p->end = skip_quals(r, i + 1, end, &p->quals);
        i = p->end;
        t = p;
    }

    size_t open = NO_TOKEN, close = NO_TOKEN;
    if (i < end && is_punct(&toks[i], "(") && is_nested(r, i, end, ctx)) {
        open = i;
        close = match(toks, i, end);
        if (close == end) {
            r->failed = 1;
            return t;
        }
        i = close + 1;
    } else if (i < end && toks[i].kind == TOK_NAME && !is_attr_word(&toks[i])) {
        *name = i++;
    }

    type_t *list[16];
    size_t n = 0;
    while (i < end && n < (sizeof(list) / sizeof(list)[0]) && !r->failed) {
        type_t *s;
        size_t c;
        if (is_bracket(toks, i, end)) {
            c = match(toks, i, end);
            if (c == end) break;
            int slice = c == i + 2 && is_punct(&toks[i + 1], "..");
            s = new_type(r, slice ? TY_SLICE : TY_ARRAY);
            s->first = i;
            s->end = c + 1;
        } else if (is_punct(&toks[i], "(")) {
            c = match(toks, i, end);
            if (c == end) break;
            s = read_params(r, i, c);
        } else {
            break;
        }
        list[n++] = s;
        i = c + 1;
    }
    for (size_t k = n; k-- > 0;) {
        list[k]->elem = t;
        t = list[k];
    }
    *pos = i;

    if (open != NO_TOKEN && !r->failed) {
        size_t in = open + 1;
        t->parens++;
        t = read_declarator(r, &in, close, t, ctx, name);
        if (in != close) r->failed = 1;
    }
    return t;
}
#line 588 "src/typetree.c-l"
// What follows a declarator up to end (its tail): nothing, = value,
// : width, or attributes. Sets n->tail_end and n->value. Returns 0 for
// anything else (the declarator was not read to its end).
static int read_tail(const reader_t *r, ty_name_t *n, size_t end) {
    const token_t *toks = r->toks;
    n->tail_end = end;
    n->value = NO_TOKEN;
    if (n->end == end) return 1;
    const token_t *t = &toks[n->end];
    if (!is_punct(t, "=") && !is_punct(t, ":") && !is_attr_word(t)) return 0;
    for (size_t i = n->end; i < end; i++) {
        if (is_punct(&toks[i], "=")) {
            n->value = i;
            break;
        }
        if (is_open(&toks[i])) i = match(toks, i, end);
    }
    return 1;
}
#line 608 "src/typetree.c-l"
// One parameter, or a type with no name: its words, then its
// declarator. Tokens first .. end - 1. Returns 0 if it can't be read.
static int read_one(reader_t *r, size_t first, size_t end, int ctx,
                    ty_name_t *out) {
    type_t base;
    unsigned storage = 0;
    size_t spec_end = read_specs(r, first, end, &base, &storage);
    if (spec_end == first) r->failed = 1;            // no type at all
    if (r->failed) return 0;

    size_t pos;
    type_t *t = read_prefix(r, spec_end, end, copy_type(&base), &pos);
    out->name = NO_TOKEN;
    out->first = pos;
    out->type = read_declarator(r, &pos, end, t, ctx, &out->name);
    out->end = pos;
    if (!read_tail(r, out, end)) r->failed = 1;
    if (ctx == D_ABSTRACT && pos != end) r->failed = 1;
    return !r->failed;
}
#line 629 "src/typetree.c-l"
int ty_read_param(const cl_file_t *f, const node_t *generic, size_t first,
                  size_t end, ty_name_t *out) {
    reader_t r = {f, f->tokens.items, generic, 0};
    return read_one(&r, first, end, D_EITHER, out);
}
#line 635 "src/typetree.c-l"
type_t *ty_read_type(const cl_file_t *f, const node_t *generic, size_t first,
                     size_t end) {
    reader_t r = {f, f->tokens.items, generic, 0};
    ty_name_t n;
    if (!read_one(&r, first, end, D_ABSTRACT, &n)) return NULL;
    return n.type;
}
#line 643 "src/typetree.c-l"
int ty_read_decl(const cl_file_t *f, const node_t *generic, size_t first,
                 size_t end, ty_decl_t *out) {
    reader_t r = {f, f->tokens.items, generic, 0};
    const token_t *toks = r.toks;
    memset(out, 0, sizeof *out);
    out->file = f;
    out->first = first;
    out->end = end;

    type_t base;
    size_t spec_end = read_specs(&r, first, end, &base, &out->storage);
    if (r.failed) return 0;
    out->base = copy_type(&base);

    // (a function with a body ends at its {, not with a ;)
    size_t stop = end > first && is_punct(&toks[end - 1], ";") ? end - 1 : end;
    size_t i = spec_end;
    while (i < stop) {
        // each name gets its own tree, on its own copy of the base
        ty_name_t n;
        size_t after;
        type_t *t = read_prefix(&r, spec_end, stop, copy_type(&base), &after);
        size_t pos = out->count == 0 ? after : i;
        size_t part_end = next_comma(toks, pos, stop);
        n.name = NO_TOKEN;
        n.first = pos;
        n.type = read_declarator(&r, &pos, part_end, t, D_NAMED, &n.name);
        n.end = pos;
        if (r.failed || !read_tail(&r, &n, part_end)) {
            ty_decl_free(out);
            return 0;
        }
        if (out->count == out->cap) {
            out->cap = out->cap ? out->cap * 2 : 4;
            out->names = realloc(out->names, out->cap * sizeof *out->names);
            if (!out->names) {
                fprintf(stderr, "clc: out of memory\n");
                exit(1);
            }
        }
        out->names[out->count++] = n;
        i = part_end + 1;
    }
    return 1;
}
#line 689 "src/typetree.c-l"
void ty_decl_free(ty_decl_t *d) {
    free(d->names);
    d->names = NULL;
    d->count = d->cap = 0;
}
#line 695 "src/typetree.c-l"
int ty_next_field(const cl_file_t *f, size_t *pos, size_t *first, size_t *end) {
    const token_t *toks = f->tokens.items;
    size_t n = f->tokens.count;
    size_t i = *pos;
    while (i < n && (toks[i].kind == TOK_DIRECTIVE || is_punct(&toks[i], ";"))) i++;
    if (i >= n || toks[i].kind == TOK_EOF || is_punct(&toks[i], "}")) return 0;
    *first = i;
    for (; i < n && toks[i].kind != TOK_EOF; i++) {
        if (is_punct(&toks[i], ";")) {
            i++;
            break;
        }
        if (is_punct(&toks[i], "}")) break;
        if (is_open(&toks[i])) i = match(toks, i, n);
    }
    *end = i;
    *pos = i;
    return 1;
}
#line 731 "src/typetree.c-l"
void ty_set_writer(ty_writer_fn *fn, void *ctx) {
    writer = fn;
    writer_ctx = ctx;
}
#line 740 "src/typetree.c-l"
// What token i of f is written as: itself, or with TY_C its C text
// (f->replace). NULL: it is not written (a default value, or replaced
// by nothing). A type alone (no TY_FULL) has all its tokens: one
// replaced by nothing is written as itself.
static const char *token_text(const cl_file_t *f, size_t i, int flags,
                              size_t *len) {
    const token_t *t = &f->tokens.items[i];
    if (flags & TY_C) {
        int full = flags & TY_FULL;
        const char *r = f->replace ? f->replace[i] : NULL;
        int gone = r && !*r;
        if (full && (gone || (f->hidden && f->hidden[i]))) return NULL;
        if (r && !gone) {
            // (in static { } an item's first token is "static int": the
            // static is not the type)
            if (!full && strncmp(r, "static ", 7) == 0) r += 7;
            *len = strlen(r);
            return r;
        }
    }
    *len = t->len;
    return t->start;
}
#line 764 "src/typetree.c-l"
// Tokens first .. end - 1 of f as they were written, with the text
// between them (spaces, comments).
static void add_tokens(strbuf_t *b, const cl_file_t *f, size_t first,
                       size_t end, int flags) {
    const token_t *toks = f->tokens.items;
    int any = 0;
    for (size_t i = first; i < end; i++) {
        size_t len;
        const char *s = token_text(f, i, flags, &len);
        if (!s) continue;
        if (any) {
            const char *gap = toks[i - 1].start + toks[i - 1].len;
            strbuf_add(b, gap, (size_t)(toks[i].start - gap));
        }
        strbuf_add(b, s, len);
        any = 1;
    }
}
#line 783 "src/typetree.c-l"
static void add_quals(strbuf_t *b, unsigned quals) {
    if (quals & TQ_CONST) type_text_add(b, "const", 5);
    if (quals & TQ_VOLATILE) type_text_add(b, "volatile", 8);
    if (quals & TQ_RESTRICT) type_text_add(b, "restrict", 8);
    if (quals & TQ_ATOMIC) type_text_add(b, "_Atomic", 7);
}
#line 790 "src/typetree.c-l"
// A base's words that are not the type: static, inline, attributes.
static void add_storage_words(strbuf_t *b, const type_t *t, int flags) {
    const token_t *toks = t->file->tokens.items;
    for (size_t i = t->first; i < t->end; i++) {
        size_t after = skip_attr(toks, i, t->end);
        if (after != i) {
            if (b->len) strbuf_add_str(b, " ");
            add_tokens(b, t->file, i, after, flags);
            i = after - 1;
        } else if (storage_flag(&toks[i])) {
            if ((flags & 512) && storage_flag(&toks[i]) == TS_INLINE) continue;
            type_text_add(b, toks[i].start, toks[i].len);
        } else if (is_open(&toks[i])) {
            i = match(toks, i, t->end);
        }
    }
}
#line 808 "src/typetree.c-l"
// A base's type words alone: unsigned long, struct point, size_t
// (no static, const, attributes or struct body).
static void add_type_words(strbuf_t *b, const type_t *t, int flags) {
    const token_t *toks = t->file->tokens.items;
    for (size_t i = t->first; i < t->end; i++) {
        const token_t *k = &toks[i];
        size_t after = skip_attr(toks, i, t->end);
        if (after != i) {
            i = after - 1;
            continue;
        }
        if (storage_flag(k)) continue;
        if (qual_flag(k) && !(i + 1 < t->end && is_punct(&toks[i + 1], "("))) continue;
        if (is_punct(k, "{")) {
            i = match(toks, i, t->end);
            continue;
        }
        size_t len;
        const char *s = token_text(t->file, i, flags, &len);
        if (s) type_text_add(b, s, len);
    }
}
#line 831 "src/typetree.c-l"
// The base at the end of t's tree (through pointers, arrays, ...).
static const type_t *base_of(const type_t *t) {
    while (t->elem) t = t->elem;
    return t;
}
#line 837 "src/typetree.c-l"
// The C name of a generic struct's version ([int]pair: pair__int), or
// NULL if its struct is not found. New memory.
static char *version_name(const type_t *t) {
    const cl_file_t *owner;
    const node_t *def = generic_lookup(t->file, t->name, 1, &owner);
    if (!def || def->name_count != t->arg_count) return NULL;
    char **types = alloc((t->arg_count + 1) * sizeof *types);
    for (size_t k = 0; k < t->arg_count; k++) {
        strbuf_t b = {0};
        print_type(t->args[k], NULL, TY_C, &b);
        strbuf_add(&b, "", 0);
        types[k] = b.data;
    }
    char *name = generic_version_name(owner, def, types);
    for (size_t k = 0; k < t->arg_count; k++) free(types[k]);
    free(types);
    return name;
}
#line 856 "src/typetree.c-l"
// The generic ([T] ...) of g whose definition holds token tok, or NULL.
static const node_t *generic_at(const cl_file_t *g, size_t tok) {
    for (size_t i = 0; g->tree && i < g->tree->kid_count; i++) {
        const node_t *d = g->tree->kids[i];
        if (d->kind == NODE_GENERIC_DEF && tok >= d->first && tok <= d->last) return d;
    }
    return NULL;
}
#line 865 "src/typetree.c-l"
static int is_tag_word(const token_t *t) {
    return is_name(t, "struct") || is_name(t, "union") || is_name(t, "enum");
}
#line 869 "src/typetree.c-l"
// TY_MEANT: a leaf by what its names mean (see typetree.h). b is empty.
static void meant_leaf(const type_t *t, int flags, strbuf_t *b) {
    int c = flags & TY_C;
    int sub = flags & (TY_C | TY_MEANT | TY_QUALS | TY_EMIT);   // for the types in it
    if (t->kind == TY_SLICE) {                       // int[..], slice__int
        strbuf_t elem = {0};
        print_type(t->elem, NULL, sub, &elem);
        strbuf_add(&elem, "", 0);
        if (c && slice_generic("slice")) {
            char *name = slice_version_name(elem.data);
            strbuf_add_str(b, name);
            free(name);
        } else {
            strbuf_add_str(b, elem.data);
            strbuf_add_str(b, "[..]");
        }
        strbuf_free(&elem);
        return;
    }
    if ((flags & TY_QUALS) && t->quals) {
        add_quals(b, t->quals);
        strbuf_add_str(b, " ");
    }
    if (t->kind == TY_PARAM) {                       // T
        const token_t *n = &t->file->tokens.items[t->name];
        strbuf_add(b, n->start, n->len);
        return;
    }
    if (t->kind == TY_VALUE) {                       // 4
        ty_value_text(t, c, b);
        return;
    }
    const node_t *def = t->kind == TY_GENERIC && t->def_file
        ? generic_at(t->def_file, t->def_tok) : NULL;
    if (t->kind == TY_GENERIC && !def && t->file && t->name != NO_TOKEN) {
        // [double]show: a generic function's version given in [ ]
        const token_t *n = &t->file->tokens.items[t->name];
        if (c) {
            strbuf_add(b, n->start, n->len);
            for (size_t k = 0; k < t->arg_count; k++) {
                strbuf_add_str(b, "_");
                print_type(t->args[k], NULL, sub, b);
            }
        } else {
            strbuf_add_str(b, "[");
            for (size_t k = 0; k < t->arg_count; k++) {
                if (k) strbuf_add_str(b, ", ");
                print_type(t->args[k], NULL, sub, b);
            }
            strbuf_add_str(b, "]");
            strbuf_add(b, n->start, n->len);
        }
    } else if (t->kind == TY_GENERIC && !def) {
        strbuf_add_str(b, "?");
    } else if (t->kind == TY_GENERIC && c) {         // pair__int
        char **types = alloc((t->arg_count + 1) * sizeof *types);
        for (size_t k = 0; k < t->arg_count; k++) {
            strbuf_t a = {0};
            print_type(t->args[k], NULL, sub, &a);
            strbuf_add(&a, "", 0);
            types[k] = a.data;
        }
        char *name = generic_version_name(t->def_file, def, types);
        strbuf_add_str(b, name);
        free(name);
        for (size_t k = 0; k < t->arg_count; k++) free(types[k]);
        free(types);
    } else if (t->kind == TY_GENERIC) {              // [int, char *]record
        const token_t *n = &t->def_file->tokens.items[t->def_tok];
        strbuf_add_str(b, "[");
        for (size_t k = 0; k < t->arg_count; k++) {
            if (k) strbuf_add_str(b, ", ");
            print_type(t->args[k], NULL, sub, b);
        }
        strbuf_add_str(b, "]");
        strbuf_add(b, n->start, n->len);
    } else if (t->def_file && t->def_tok != NO_TOKEN) {
        // a struct / union / enum or a typedef, by its declaration
        const cl_file_t *g = t->def_file;
        const token_t *toks = g->tokens.items;
        const token_t *n = &toks[t->def_tok];
        const token_t *word = t->def_tok > 0 && is_tag_word(&toks[t->def_tok - 1])
            ? &toks[t->def_tok - 1] : NULL;
        if (c && g->module) {                        // cl_module_bitset_t
            strbuf_add_str(b, "cl_module_");
            strbuf_add_str(b, g->c_module);
            strbuf_add_str(b, "_");
        } else if (word && (!c || g->is_header)) {
            // struct point; for C in c-like files the name alone (it
            // has its typedef)
            strbuf_add(b, word->start, word->len);
            strbuf_add_str(b, " ");
        }
        if (!c && g->module) {                       // bitset.t
            strbuf_add_str(b, g->module);
            strbuf_add_str(b, ".");
        }
        strbuf_add(b, n->start, n->len);
    } else if (t->text) {                            // size_t
        strbuf_add_str(b, t->text);
    } else if (t->file && t->name != NO_TOKEN && t->tag == TAG_NONE &&
               !t->def_file) {                       // uint64_t, FILE
        const token_t *n = &t->file->tokens.items[t->name];
        strbuf_add(b, n->start, n->len);
    } else if (t->base == T_NAMED || t->base == T_UNKNOWN) {
        if ((flags & TY_EMIT) && t->file && t->end > t->first) {
            add_type_words(b, t, TY_C);              // typeof(x): as written
        } else {
            strbuf_add_str(b, "?");
        }
    } else {                                         // unsigned long
        strbuf_add_str(b, c ? base_c_name(t->base) : base_text(t->base));
    }
}
#line 984 "src/typetree.c-l"
// The words before a declarator: the base (const char, struct point,
// [int]pair), or what is written in its place: a slice's C name
// (slice__int), a type before the name (int[..]). b is empty.
static void leaf_text(const type_t *t, int flags, strbuf_t *b) {
    int full = flags & TY_FULL;
    if (flags & TY_MEANT) {
        meant_leaf(t, flags, b);
        return;
    }
    if (!(flags & TY_C) && t->kind != TY_BASE && t->kind != TY_GENERIC &&
        t->kind != TY_PARAM) {
        print_type(t, NULL, flags | 256, b);     // int[..]
        return;
    }
    if (t->kind == TY_SLICE) {                           // slice__int
        strbuf_t elem = {0};
        print_type(t->elem, NULL, TY_C, &elem);
        strbuf_add(&elem, "", 0);
        const type_t *base = base_of(t);
        if (full && base->file) add_storage_words(b, base, flags);
        if (slice_generic("slice")) {
            char *name = slice_version_name(elem.data);
            type_text_add(b, name, strlen(name));
            free(name);
        } else {
            type_text_add(b, "slice__?", 8);
        }
        strbuf_free(&elem);
        return;
    }
    if (t->kind == TY_VALUE) {                           // 4
        ty_value_text(t, flags & TY_C, b);
        return;
    }
    if (!t->file) {                                      // a made type
        add_quals(b, t->quals);
        const char *name = t->text ? t->text :
                           t->base == T_UNKNOWN ? "?" : base_c_name(t->base);
        type_text_add(b, name, strlen(name));
        return;
    }
    char *version = t->kind == TY_GENERIC && (flags & TY_C) ? version_name(t) : NULL;
    if (version) {                                       // pair__int
        if (full) add_storage_words(b, t, flags);
        add_quals(b, t->quals);
        type_text_add(b, version, strlen(version));
        free(version);
    } else if (full) {
        add_tokens(b, t->file, t->first, t->end, flags);
    } else if (t->kind == TY_GENERIC) {                  // [int, char *]record
        const token_t *name = &t->file->tokens.items[t->name];
        add_quals(b, t->quals);
        if (b->len) strbuf_add_str(b, " ");
        strbuf_add_str(b, "[");
        for (size_t k = 0; k < t->arg_count; k++) {
            if (k) strbuf_add_str(b, ", ");
            print_type(t->args[k], NULL, flags & ~256, b);
        }
        strbuf_add_str(b, "]");
        strbuf_add(b, name->start, name->len);
    } else {
        add_quals(b, t->quals);
        add_type_words(b, t, flags);
    }
}
#line 1050 "src/typetree.c-l"
static void add_leaf(const type_t *t, int flags, strbuf_t *out) {
    strbuf_t b = {0};
    leaf_text(t, flags, &b);
    if (b.len) strbuf_add(out, b.data, b.len);
    strbuf_free(&b);
}
#line 1057 "src/typetree.c-l"
// Puts before / after around d.
static void wrap(strbuf_t *d, const char *before, const char *after) {
    strbuf_t n = {0};
    strbuf_add_str(&n, before);
    if (d->len) strbuf_add(&n, d->data, d->len);
    strbuf_add_str(&n, after);
    strbuf_free(d);
    *d = n;
}
#line 1071 "src/typetree.c-l"
// A name's tail: = 1, : 3, attributes (in C: no default value).
static void add_tail(const cl_file_t *f, const ty_name_t *n, int flags,
                     strbuf_t *out) {
    strbuf_t tail = {0};
    if (n->tail_end > n->end) add_tokens(&tail, f, n->end, n->tail_end, flags);
    if (tail.len) {
        strbuf_add_str(out, " ");
        strbuf_add(out, tail.data, tail.len);
    }
    strbuf_free(&tail);
}
#line 1083 "src/typetree.c-l"
// A function's parameters: (int a, char *b), (void), (int, ...).
static void add_params(const type_t *t, strbuf_t *d, int flags) {
    int sub = (flags & ~256) | 1024;
    strbuf_add_str(d, "(");
    if (t->void_params) strbuf_add_str(d, "void");
    for (size_t k = 0; k < t->param_count; k++) {
        const ty_name_t *p = &t->params[k];
        if (k) strbuf_add_str(d, ", ");
        if (flags & TY_EMIT) {                       // with its name
            strbuf_t name = {0};
            if (p->name != NO_TOKEN && !(flags & 1024)) {
                const token_t *n = &t->file->tokens.items[p->name];
                strbuf_add(&name, n->start, n->len);
            }
            print_type(p->type, name.data, sub, d);
            strbuf_free(&name);
            continue;
        }
        if (!(flags & TY_FULL)) {
            print_type(p->type, NULL, sub, d);
            continue;
        }
        strbuf_t pd = {0};
        if (p->name != NO_TOKEN) add_tokens(&pd, t->file, p->name, p->name + 1, sub);
        int pf = sub;
        const type_t *leaf = add_declarator(p->type, &pd, &pf);
        add_with_leaf(leaf, &pd, pf, d);
        add_tail(t->file, p, sub, d);
        strbuf_free(&pd);
    }
    if (t->variadic) strbuf_add_str(d, t->param_count ? ", ..." : "...");
    strbuf_add_str(d, ")");
}
#line 1117 "src/typetree.c-l"
// Is t the end of a declarator: written as words before it?
static int is_leaf(const type_t *t, int flags) {
    if (t->kind == TY_BASE || t->kind == TY_GENERIC || t->kind == TY_PARAM ||
        t->kind == TY_VALUE) {
        return 1;
    }
    if (flags & TY_C) return t->kind == TY_SLICE;
    return t->prefix && !(flags & (256 | TY_MEANT));
}
#line 1127 "src/typetree.c-l"
// Writes t's declarator around d (the name, and what is nearer to it
// than t), the reader's steps backwards:
//     d = "p", t = pointer to array [3] of int  ->  "(*p)[3]"
// Returns the leaf: the type whose words come before the declarator
// (*flagp: how to write it; inside a function type TY_MEANT ends).
static const type_t *add_declarator(const type_t *t, strbuf_t *d, int *flagp) {
    int star = 0;            // d starts with a *
    int flags = *flagp;
    const type_t *top = t;
    for (;;) {
        *flagp = flags;
        int leaf = is_leaf(t, flags);
        // ( ) as written (a type alone: only the needed ones);
        // (*p)[3] and (*f)(int) need them
        int parens = (flags & TY_FULL) ? t->parens : 0;
        if (!leaf && star && t->kind != TY_POINTER && parens == 0) parens = 1;
        if (leaf && t->kind == TY_SLICE) parens = 0;     // slice__int *p
        for (int k = 0; k < parens; k++) wrap(d, "(", ")");
        if (parens) star = 0;
        if (leaf) return t;

        switch (t->kind) {
        case TY_POINTER: {
            strbuf_t s = {0};
            if ((flags & TY_FULL) && t->file) {
                add_tokens(&s, t->file, t->first, t->end, flags);
            } else {
                // (restrict doesn't change a type, and headers differ)
                strbuf_add_str(&s, "*");
                if (flags & TY_EMIT) {
                    add_quals(&s, t->quals);
                } else if (!(flags & TY_MEANT) || (flags & TY_QUALS)) {
                    add_quals(&s, t->quals & ~(unsigned)TQ_RESTRICT);
                }
            }
            if (d->len && is_word_char(s.data[s.len - 1])) strbuf_add_str(&s, " ");
            wrap(d, s.data, "");
            strbuf_free(&s);
            star = 1;
            break;
        }
        case TY_ARRAY:
            if (!t->file) {
                strbuf_add_str(d, "[]");
            } else if (!(flags & TY_EMIT)) {
                add_tokens(d, t->file, t->first, t->end, flags);
            } else if (!writer || !writer(writer_ctx, t->file, t->first, t->end, d)) {
                add_tokens(d, t->file, t->first, t->end, TY_C | TY_FULL);
            }
            star = 0;
            break;
        case TY_SLICE:
            strbuf_add_str(d, "[..]");
            star = 0;
            break;
        case TY_FUNC:
            if ((flags & TY_MEANT) && !(flags & TY_EMIT)) flags = TY_C;   // as its C text
            // (only the declared function's parameters have names)
            add_params(t, d, t == top ? flags : flags | 1024);
            star = 0;
            break;
        default:
            break;
        }
        t = t->elem;
    }
}
#line 1195 "src/typetree.c-l"
// The leaf's words, then the declarator: "int" + "(*p)[3]".
static void add_with_leaf(const type_t *leaf, const strbuf_t *d, int flags,
                          strbuf_t *out) {
    size_t start = out->len;
    add_leaf(leaf, flags, out);
    if (!d->len) return;
    if (out->len > start && d->data[0] != '[') strbuf_add_str(out, " ");
    strbuf_add(out, d->data, d->len);
}
#line 1205 "src/typetree.c-l"
static void print_type(const type_t *t, const char *name, int flags,
                       strbuf_t *out) {
    strbuf_t d = {0};
    if (name) strbuf_add_str(&d, name);
    const type_t *leaf = add_declarator(t, &d, &flags);
    add_with_leaf(leaf, &d, flags & ~256, out);
    strbuf_free(&d);
}
#line 1214 "src/typetree.c-l"
static int print_flags(int flags) {
    flags &= TY_C | TY_FULL | TY_MEANT | TY_QUALS | TY_EMIT;
    if (flags & TY_EMIT) flags = TY_EMIT | TY_C | TY_MEANT | TY_QUALS;
    return flags;
}
#line 1220 "src/typetree.c-l"
void ty_print(const type_t *t, const char *name, int flags, strbuf_t *out) {
    print_type(t, name, print_flags(flags), out);
}
#line 1224 "src/typetree.c-l"
void ty_print_parts(const type_t *t, const char *name, int flags,
                    strbuf_t *leaf, strbuf_t *declarator) {
    flags = print_flags(flags);
    if (name) strbuf_add_str(declarator, name);
    const type_t *l = add_declarator(t, declarator, &flags);
    add_leaf(l, flags & ~256, leaf);
}
#line 1232 "src/typetree.c-l"
void ty_storage_words(const type_t *base, int no_inline, strbuf_t *out) {
    if (base && base->file) {
        add_storage_words(out, base, TY_C | TY_FULL | (no_inline ? 512 : 0));
    }
}
#line 1238 "src/typetree.c-l"
void ty_print_decl(const ty_decl_t *d, strbuf_t *out) {
    int flags = TY_FULL;
    if (!d->count) add_leaf(d->base, flags, out);
    for (size_t k = 0; k < d->count; k++) {
        const ty_name_t *n = &d->names[k];
        strbuf_t nd = {0};
        if (n->name != NO_TOKEN) add_tokens(&nd, d->file, n->name, n->name + 1, flags);
        int nf = flags;
        const type_t *leaf = add_declarator(n->type, &nd, &nf);
        if (k == 0) {
            add_with_leaf(leaf, &nd, nf, out);
        } else {
            strbuf_add_str(out, ", ");
            strbuf_add(out, nd.data ? nd.data : "", nd.len);
        }
        add_tail(d->file, n, flags, out);
        strbuf_free(&nd);
    }
    if (d->end > d->first && is_punct(&d->file->tokens.items[d->end - 1], ";")) {
        strbuf_add_str(out, ";");
    }
}
#line 1261 "src/typetree.c-l"
void ty_describe(const type_t *t, strbuf_t *out) {
    for (;;) {
        switch (t->kind) {
        case TY_POINTER:
            if (t->quals) {
                add_quals(out, t->quals);
                strbuf_add_str(out, " ");
            }
            strbuf_add_str(out, "pointer to ");
            break;
        case TY_ARRAY:
            strbuf_add_str(out, "array ");
            if (t->file && t->end > t->first + 2) {
                add_tokens(out, t->file, t->first, t->end, 0);
                strbuf_add_str(out, " ");
            }
            strbuf_add_str(out, "of ");
            break;
        case TY_SLICE:
            strbuf_add_str(out, "slice of ");
            break;
        case TY_FUNC:
            strbuf_add_str(out, "function (");
            if (t->void_params) strbuf_add_str(out, "void");
            for (size_t k = 0; k < t->param_count; k++) {
                if (k) strbuf_add_str(out, ", ");
                ty_describe(t->params[k].type, out);
            }
            if (t->variadic) strbuf_add_str(out, t->param_count ? ", ..." : "...");
            strbuf_add_str(out, ") returning ");
            break;
        default: {
            strbuf_t leaf = {0};
            add_leaf(t, 0, &leaf);
            strbuf_add(out, leaf.data ? leaf.data : "", leaf.len);
            if (t->kind == TY_PARAM) strbuf_add_str(out, " (a type name)");
            strbuf_free(&leaf);
            return;
        }
        }
        t = t->elem;
    }
}
#line 1305 "src/typetree.c-l"
int ty_is_clike(const type_t *t) {
    for (; t; t = t->elem) {
        if (t->kind == TY_SLICE || t->kind == TY_GENERIC || t->kind == TY_PARAM) return 1;
        for (size_t k = 0; k < t->param_count; k++) {
            if (ty_is_clike(t->params[k].type)) return 1;
        }
    }
    return 0;
}
