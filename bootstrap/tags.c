#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>

#line 1 "src/tags.c-l"
#include "tags.h"
#line 3 "src/tags.c-l"
#include <stdlib.h>
#line 4 "src/tags.c-l"
#include <string.h>
#line 6 "src/tags.c-l"
#include "parser.h"

#line 8 "src/tags.c-l"
static int is_punct(const token_t *t, const char *text);
#line 12 "src/tags.c-l"
static int is_name(const token_t *t, const char *text);
#line 16 "src/tags.c-l"
static int same_text(const token_t *a, const token_t *b);
#line 20 "src/tags.c-l"
static int is_open(const token_t *t);
#line 24 "src/tags.c-l"
static int is_close(const token_t *t);
#line 28 "src/tags.c-l"
static size_t match(const token_t *toks, size_t open);
#line 39 "src/tags.c-l"
static int name_taken(const cl_file_t *f, const token_t *tag);
#line 66 "src/tags.c-l"
static void wrap_token(cl_file_t *f, size_t i, const char *before,
                       const char *after);
#line 79 "src/tags.c-l"
static void decl_typedefs(cl_file_t *f, const node_t *d, int top);
#line 127 "src/tags.c-l"
static void visit(cl_file_t *f, const node_t *n);
#line 140 "src/tags.c-l"
void tag_typedefs(cl_file_t *f);
#line 149 "src/tags.c-l"
static void set_text(cl_file_t *f, size_t i, const char *text);
#line 157 "src/tags.c-l"
static int has_word(const token_t *toks, size_t first, size_t end, const char *word);
#line 168 "src/tags.c-l"
void static_blocks(cl_file_t *f);
#line 8 "src/tags.c-l"
static int is_punct(const token_t *t, const char *text) {
    return t->kind == TOK_PUNCT && tok_is(t, text);
}
#line 12 "src/tags.c-l"
static int is_name(const token_t *t, const char *text) {
    return t->kind == TOK_NAME && tok_is(t, text);
}
#line 16 "src/tags.c-l"
static int same_text(const token_t *a, const token_t *b) {
    return a->len == b->len && memcmp(a->start, b->start, a->len) == 0;
}
#line 20 "src/tags.c-l"
static int is_open(const token_t *t) {
    return is_punct(t, "(") || is_punct(t, "[") || is_punct(t, "{");
}
#line 24 "src/tags.c-l"
static int is_close(const token_t *t) {
    return is_punct(t, ")") || is_punct(t, "]") || is_punct(t, "}");
}
#line 28 "src/tags.c-l"
static size_t match(const token_t *toks, size_t open) {
    int depth = 0;
    for (size_t i = open;; i++) {
        if (toks[i].kind == TOK_EOF) return i;
        if (is_open(&toks[i])) depth++;
        if (is_close(&toks[i]) && --depth == 0) return i;
    }
}
#line 37 "src/tags.c-l"
// Is the name `tag` already used at the top of f for something else?
// (a variable, a function, or a typedef that is not "struct tag")
static int name_taken(const cl_file_t *f, const token_t *tag) {
    const token_t *toks = f->tokens.items;
    for (size_t i = 0; i < f->tree->kid_count; i++) {
        const node_t *n = f->tree->kids[i];
        if (n->kind == NODE_FUNC && n->name != NO_TOKEN &&
            same_text(&toks[n->name], tag)) {
            return 1;
        }
        if (n->kind != NODE_DECL) continue;
        for (size_t k = 0; k < n->name_count; k++) {
            if (!same_text(&toks[n->names[k]], tag)) continue;
            // typedef struct point point;  is the same typedef: fine
            int same = 0, is_typedef = 0;
            for (size_t j = n->first; j < n->last; j++) {
                if (is_name(&toks[j], "typedef")) is_typedef = 1;
                if ((is_name(&toks[j], "struct") || is_name(&toks[j], "union") ||
                     is_name(&toks[j], "enum")) && same_text(&toks[j + 1], tag)) {
                    same = 1;
                }
            }
            if (!(is_typedef && same)) return 1;
        }
    }
    return 0;
}
#line 65 "src/tags.c-l"
// Token i is written as  before + (its current text) + after.
static void wrap_token(cl_file_t *f, size_t i, const char *before,
                       const char *after) {
    const token_t *t = &f->tokens.items[i];
    strbuf_t b = {0};
    strbuf_add_str(&b, before);
    if (f->replace[i]) strbuf_add_str(&b, f->replace[i]);
    else strbuf_add(&b, t->start, t->len);
    strbuf_add_str(&b, after);
    free(f->replace[i]);
    f->replace[i] = b.data;
}
#line 78 "src/tags.c-l"
// The struct / union / enum definitions directly in declaration d.
static void decl_typedefs(cl_file_t *f, const node_t *d, int top) {
    const token_t *toks = f->tokens.items;

    for (size_t i = d->first; i < d->last; i++) {
        // not inside ( ) [ ]; inside { } yes: struct outer { struct inner
        // { ... } in; } makes inner a name for the whole file too
        if (is_open(&toks[i]) && !is_punct(&toks[i], "{")) {
            i = match(toks, i);
            continue;
        }
        int is_enum = is_name(&toks[i], "enum");
        if (!is_enum && !is_name(&toks[i], "struct") && !is_name(&toks[i], "union")) {
            continue;
        }
        size_t tag = i + 1;
        if (toks[tag].kind != TOK_NAME) continue;
        int body = is_punct(&toks[tag + 1], "{");
        int alone = i == d->first && tag + 1 == d->last;    // struct node;
        if (!body && !alone) continue;
        if (is_enum && !body) continue;          // C has no enum forward decl
        if (name_taken(f, &toks[tag])) continue;

        // the name as written in C (a module's C name, if renamed)
        const char *name = f->replace[tag];
        strbuf_t td = {0};
        strbuf_add_str(&td, is_enum ? " typedef enum " :
                            is_name(&toks[i], "union") ? "typedef union " :
                            "typedef struct ");
        if (name) strbuf_add_str(&td, name);
        else strbuf_add(&td, toks[tag].start, toks[tag].len);
        strbuf_add_str(&td, " ");
        if (name) strbuf_add_str(&td, name);
        else strbuf_add(&td, toks[tag].start, toks[tag].len);
        strbuf_add_str(&td, ";");

        if (is_enum) {
            wrap_token(f, d->last, "", td.data);        // after the ;
        } else if (top) {
            strbuf_add_str(&f->tag_forward, td.data);   // before all types
            strbuf_add_str(&f->tag_forward, "\n");
        } else {
            strbuf_add_str(&td, " ");
            wrap_token(f, d->first, td.data, "");       // before it all
        }
        strbuf_free(&td);
    }
}
#line 127 "src/tags.c-l"
static void visit(cl_file_t *f, const node_t *n) {
    if (n->kind == NODE_GENERIC_DEF) return;     // its versions get their own
    if (n->kind == NODE_DECL) {
        decl_typedefs(f, n, 0);
        return;
    }
    if (n->kind == NODE_FOR) {                   // skip for ( decl; ...)
        visit(f, n->kids[n->kid_count - 1]);
        return;
    }
    for (size_t i = 0; i < n->kid_count; i++) visit(f, n->kids[i]);
}
#line 140 "src/tags.c-l"
void tag_typedefs(cl_file_t *f) {
    for (size_t i = 0; i < f->tree->kid_count; i++) {
        const node_t *n = f->tree->kids[i];
        if (n->kind == NODE_DECL) decl_typedefs(f, n, 1);
        else visit(f, n);
    }
}
#line 148 "src/tags.c-l"
// Token i is written as text.
static void set_text(cl_file_t *f, size_t i, const char *text) {
    strbuf_t b = {0};
    strbuf_add(&b, text, strlen(text));
    free(f->replace[i]);
    f->replace[i] = b.data;
}
#line 156 "src/tags.c-l"
// Does token range first .. end-1 have the word `word` (outside brackets)?
static int has_word(const token_t *toks, size_t first, size_t end, const char *word) {
    for (size_t i = first; i < end; i++) {
        if (is_open(&toks[i])) {
            i = match(toks, i);
            continue;
        }
        if (is_name(&toks[i], word)) return 1;
    }
    return 0;
}
#line 168 "src/tags.c-l"
void static_blocks(cl_file_t *f) {
    const token_t *toks = f->tokens.items;
    for (size_t k = 0; k < f->tree->kid_count; k++) {
        const node_t *n = f->tree->kids[k];
        if (n->kind == NODE_STATIC_MARK) {
            if (n->first == n->last) {                    // static #macro
                set_text(f, n->first, "");
            } else if (is_punct(&f->tokens.items[n->first], "}")) {   // } or };
                set_text(f, n->first, "/* end of static { */");
                if (n->last != n->first) set_text(f, n->last, "");
            } else {                                      // static {
                set_text(f, n->first, "/* static");     // the space stays
                set_text(f, n->last, "{ */");
            }
            continue;
        }
        if (!n->static_block) continue;
        size_t end;
        if (n->kind == NODE_FUNC && n->name != NO_TOKEN) {
            end = n->name;                                // its head
        } else if (n->kind == NODE_DECL && n->name_count > 0 &&
                   !has_word(toks, n->first, n->last, "typedef")) {
            end = n->last;
        } else {
            continue;                                     // types, generics
        }
        if (has_word(toks, n->first, end, "static") ||
            has_word(toks, n->first, end, "extern")) {
            continue;
        }
        wrap_token(f, n->first, "static ", "");
    }
}
