#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>

#line 1 "src/decls.c-l"
// clc -decls: every declaration and type of a file read into type trees
// (typetree.h), shown in words, and checked: printed back from its tree
// it must be what was written.

#include <stdio.h>
#line 6 "src/decls.c-l"
#include <stdlib.h>
#line 7 "src/decls.c-l"
#include <string.h>
#line 9 "src/decls.c-l"
#include "typetree.h"

#line 11 "src/decls.c-l"
typedef struct {
    const cl_file_t *f;
    int show;            // print the names and their trees
    int ok;
} checker_t;
#line 17 "src/decls.c-l"
static void walk(checker_t *c, const node_t *n, const node_t *generic);
#line 19 "src/decls.c-l"
static void error_at(checker_t *c, size_t tok, const char *msg, const char *text);
#line 27 "src/decls.c-l"
static void add_squeezed(strbuf_t *b, const char *s, size_t n);
#line 37 "src/decls.c-l"
static int same_tokens(const cl_file_t *f, size_t first, size_t end,
                       const strbuf_t *text);
#line 59 "src/decls.c-l"
static void show(checker_t *c, size_t at, size_t name, const type_t *type);
#line 78 "src/decls.c-l"
static void check_decl(checker_t *c, const node_t *generic, size_t first,
                       size_t end);
#line 82 "src/decls.c-l"
static void check_fields(checker_t *c, const node_t *generic, const type_t *t);
#line 93 "src/decls.c-l"
static int has_statement_word(const token_t *toks, size_t first, size_t end);
#line 106 "src/decls.c-l"
static void check_decl(checker_t *c, const node_t *generic, size_t first,
                       size_t end);
#line 137 "src/decls.c-l"
static void check_type(checker_t *c, const node_t *generic, size_t first,
                       size_t end);
#line 154 "src/decls.c-l"
static void walk(checker_t *c, const node_t *n, const node_t *generic);
#line 185 "src/decls.c-l"
int print_decls(const cl_file_t *f, int show);
#line 19 "src/decls.c-l"
static void error_at(checker_t *c, size_t tok, const char *msg, const char *text) {
    const token_t *t = &c->f->tokens.items[tok];
    fprintf(stderr, "%s:%u:%u: error: %s%s\n", c->f->path, t->line, t->col,
            msg, text);
    c->ok = 0;
}
#line 26 "src/decls.c-l"
// Adds s without its spaces and line ends.
static void add_squeezed(strbuf_t *b, const char *s, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (s[i] != ' ' && s[i] != '\t' && s[i] != '\n' && s[i] != '\r') {
            strbuf_add(b, s + i, 1);
        }
    }
}
#line 35 "src/decls.c-l"
// Is text, read as tokens, the same as f's tokens first .. end - 1?
// (Spaces and comments don't count.)
static int same_tokens(const cl_file_t *f, size_t first, size_t end,
                       const strbuf_t *text) {
    strbuf_t a = {0}, b = {0};
    for (size_t i = first; i < end; i++) {
        add_squeezed(&a, f->tokens.items[i].start, f->tokens.items[i].len);
    }
    token_list_t list = {0};
    quiet_errors++;
    int ok = lex("", text->data ? text->data : "", text->len, &list);
    quiet_errors--;
    for (size_t i = 0; ok && i < list.count; i++) {
        add_squeezed(&b, list.items[i].start, list.items[i].len);
    }
    int same = ok && a.len == b.len && (a.len == 0 || memcmp(a.data, b.data, a.len) == 0);
    token_list_free(&list);
    strbuf_free(&a);
    strbuf_free(&b);
    return same;
}
#line 57 "src/decls.c-l"
// One line: "12: name: pointer to int", and for c-like types their C:
// "  =>  slice__int name".
static void show(checker_t *c, size_t at, size_t name, const type_t *type) {
    const token_t *toks = c->f->tokens.items;
    if (!c->show) return;
    strbuf_t words = {0}, cname = {0};
    ty_describe(type, &words);
    if (name != NO_TOKEN) strbuf_add(&cname, toks[name].start, toks[name].len);
    printf("%u: %s: %s", toks[at].line, cname.data ? cname.data : "(no name)",
           words.data ? words.data : "");
    if (ty_is_clike(type)) {
        strbuf_t in_c = {0};
        ty_print(type, cname.data, name != NO_TOKEN ? TY_C | TY_FULL : TY_C, &in_c);
        printf("  =>  %s", in_c.data ? in_c.data : "");
        strbuf_free(&in_c);
    }
    printf("\n");
    strbuf_free(&words);
    strbuf_free(&cname);
}
#line 81 "src/decls.c-l"
// The fields of a struct / union body are declarations too.
static void check_fields(checker_t *c, const node_t *generic, const type_t *t) {
    while (t->elem) t = t->elem;
    if (t->kind != TY_BASE || t->body == NO_TOKEN || t->tag == TAG_ENUM) return;
    size_t pos = t->body + 1, first, end;
    while (ty_next_field(c->f, &pos, &first, &end)) {
        check_decl(c, generic, first, end);
    }
}
#line 91 "src/decls.c-l"
// EMPTY return 0;  (a macro, then a statement) looks like a declaration
// to the parser: name name. Is a statement's word in first .. end - 1?
static int has_statement_word(const token_t *toks, size_t first, size_t end) {
    static const char *const words[] = {
        "return", "if", "else", "while", "for", "do", "switch", "case",
        "default", "break", "continue", "goto",
    };
    for (size_t i = first; i < end; i++) {
        for (size_t k = 0; k < sizeof words / sizeof words[0]; k++) {
            if (toks[i].kind == TOK_NAME && tok_is(&toks[i], words[k])) return 1;
        }
    }
    return 0;
}
#line 106 "src/decls.c-l"
static void check_decl(checker_t *c, const node_t *generic, size_t first,
                       size_t end) {
    const token_t *toks = c->f->tokens.items;
    if (tok_is(&toks[first], "_Static_assert") || tok_is(&toks[first], "static_assert")) {
        return;
    }
    ty_decl_t d;
    if (!ty_read_decl(c->f, generic, first, end, &d)) {
        if (has_statement_word(toks, first, end)) {
            if (c->show) printf("%u: (not a declaration)\n", toks[first].line);
        } else {
            error_at(c, first, "clc can't read this declaration", "");
        }
        return;
    }
    strbuf_t back = {0};
    ty_print_decl(&d, &back);
    if (!same_tokens(c->f, first, end, &back)) {
        error_at(c, first, "this declaration reads back as: ",
                 back.data ? back.data : "");
    }
    strbuf_free(&back);
    for (size_t k = 0; k < d.count; k++) {
        show(c, d.names[k].name != NO_TOKEN ? d.names[k].name : first,
             d.names[k].name, d.names[k].type);
    }
    check_fields(c, generic, d.base);
    ty_decl_free(&d);
}
#line 136 "src/decls.c-l"
// A type with no name: a cast, sizeof(type), a type in [ ].
static void check_type(checker_t *c, const node_t *generic, size_t first,
                       size_t end) {
    type_t *t = ty_read_type(c->f, generic, first, end);
    if (!t) {
        error_at(c, first, "clc can't read this type", "");
        return;
    }
    strbuf_t back = {0};
    ty_print(t, NULL, TY_FULL, &back);
    if (!same_tokens(c->f, first, end, &back)) {
        error_at(c, first, "this type reads back as: ", back.data ? back.data : "");
    }
    strbuf_free(&back);
    show(c, first, NO_TOKEN, t);
    check_fields(c, generic, t);
}
#line 154 "src/decls.c-l"
static void walk(checker_t *c, const node_t *n, const node_t *generic) {
    switch (n->kind) {
    case NODE_GENERIC_DEF:
        generic = n;
        break;
    case NODE_FUNC:              // its head, up to the body's {
        check_decl(c, generic, n->first, n->kids[0]->first);
        break;
    case NODE_DECL:
        check_decl(c, generic, n->first, n->last + 1);
        break;
    case NODE_TYPE: {
        // in [ ]: "n = 4" is a name and a value, "4" a value
        size_t first = n->first;
        const token_t *toks = c->f->tokens.items;
        if (n->last > first + 1 && toks[first].kind == TOK_NAME &&
            toks[first + 1].kind == TOK_PUNCT && tok_is(&toks[first + 1], "=")) {
            first += 2;
        }
        if (!ty_value_start(&toks[first])) check_type(c, generic, first, n->last + 1);
        break;
    }
    default:
        break;
    }
    for (size_t i = 0; i < n->kid_count; i++) walk(c, n->kids[i], generic);
    for (size_t i = 0; n->defaults && i < n->param_count; i++) {
        if (n->defaults[i]) walk(c, n->defaults[i], generic);
    }
}
#line 185 "src/decls.c-l"
int print_decls(const cl_file_t *f, int show) {
    checker_t c = {f, show, 1};
    walk(&c, f->tree, NULL);
    return c.ok;
}
