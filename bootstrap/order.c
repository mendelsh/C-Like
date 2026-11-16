#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>

#line 1 "src/order.c-l"
// The order of the C output: see order.h.

#include "order.h"
#line 5 "src/order.c-l"
#include <stdio.h>
#line 6 "src/order.c-l"
#include <stdlib.h>
#line 7 "src/order.c-l"
#include <string.h>
#line 9 "src/order.c-l"
#include "emit_internal.h"
#line 10 "src/order.c-l"
#include "module.h"
#line 11 "src/order.c-l"
#include "generics.h"

#line 13 "src/order.c-l"
enum { PART_HEAD = 1, PART_TYPE, PART_PROTO, PART_VAR, PART_FUNC };
#line 15 "src/order.c-l"
// What a name declared by a piece is.
enum {
    N_TAG,      // struct / union with a body: "typedef struct x x;" comes
                // first, so only a use by value needs the piece
    N_TYPEDEF,  // typedef ... name;   any use needs the piece
    N_ENUM,     // enum x { ... }      (its typedef comes after it)
    N_CONST,    // an enum constant
    N_VAR,      // a variable
    N_FUNC,     // a function (all prototypes come before variables)
};
#line 26 "src/order.c-l"
typedef struct {
    char *text;
    int kind;
} name_t;
#line 31 "src/order.c-l"
typedef struct {
    char *text;
    int pointer;   // only a pointer (or inside ( )): needs no full struct
} need_t;
#line 36 "src/order.c-l"
// One element of a file's top level: a # line or an item.
typedef struct {
    size_t tok;     // the # line's token, or NO_TOKEN
    node_t *item;   // the item, or NULL
    size_t index;   // the item's index in the file's tree
} elem_t;
#line 43 "src/order.c-l"
typedef enum { P_DIRECTIVE, P_ITEM, P_GROUP, P_VERSION } piece_kind_t;
#line 45 "src/order.c-l"
// Something written as one unit.
typedef struct {
    piece_kind_t kind;
    int part;
    size_t file;              // index in the group's files
    size_t tok;               // P_DIRECTIVE: its token
    node_t *item;             // P_ITEM
    size_t first, last;       // P_GROUP: its elements (#if .. #endif)
    int has_define;           // P_GROUP: a #define / #undef inside
    int has_func;             // P_GROUP: a function inside
    const instance_t *version;// P_VERSION
    name_t *names;            // what it declares
    size_t name_count, name_cap;
    need_t *needs;            // the names it uses
    size_t need_count, need_cap;
    int done;                 // written
    int declared;             // a tentative definition is written
    int pin;                  // P_DIRECTIVE: a # line that starts a section
    int section;              // see "sections" in order.h
    int proto_section;        // a function's prototype goes in this one
} piece_t;
#line 67 "src/order.c-l"
typedef struct {
    cl_file_t **files;
    size_t count;
    emitter_t *em;            // one per file
    elem_t **elems;           // per file
    size_t *elem_count;
    piece_t *pieces;
    size_t piece_count, piece_cap;
    strbuf_t *out;
    int header;               // declarations only: 1 a .h (emit_header), 2
                              // an imported module in a module's C code
    int library;              // a module's C code for a C project
    int section;              // the section new pieces go in
    int sections;             // how many there are
    char **macros;            // the names #defined so far
    size_t macro_count, macro_cap;
} order_t;
#line 85 "src/order.c-l"
static void *grow(void *items, size_t *cap, size_t item_size);
#line 95 "src/order.c-l"
static char *dup_text(const char *s, size_t n);
#line 106 "src/order.c-l"
static int is_punct(const token_t *t, const char *text);
#line 110 "src/order.c-l"
static int is_name(const token_t *t, const char *text);
#line 114 "src/order.c-l"
static int is_name_char(char c);
#line 120 "src/order.c-l"
static void tok_text(const emitter_t *e, size_t i, const char **s, size_t *n);
#line 131 "src/order.c-l"
static void add_name(piece_t *p, const char *s, size_t n, int kind);
#line 142 "src/order.c-l"
static void add_needs(piece_t *p, const char *s, size_t n, int pointer);
#line 160 "src/order.c-l"
static int directive_is(const token_t *t, const char *word);
#line 169 "src/order.c-l"
static int opens_if(const token_t *t);
#line 174 "src/order.c-l"
static int is_conditional(const token_t *t);
#line 182 "src/order.c-l"
static void directive_arg(const token_t *t, const char **s, size_t *n);
#line 195 "src/order.c-l"
static int note_macro(order_t *o, const token_t *t);
#line 212 "src/order.c-l"
static int is_pin(order_t *o, const token_t *t);
#line 225 "src/order.c-l"
static int item_is_static(const token_t *toks, const node_t *n);
#line 238 "src/order.c-l"
static int version_is_static(const instance_t *v);
#line 244 "src/order.c-l"
static int head_has_inline(const token_t *toks, const node_t *func);
#line 257 "src/order.c-l"
static int uses_private(const cl_file_t *g, const node_t *func);
#line 271 "src/order.c-l"
static int inline_way(const order_t *o, const cl_file_t *g, const node_t *func,
                      int is_static);
#line 278 "src/order.c-l"
static int item_inline_way(const order_t *o, size_t file, const node_t *n);
#line 284 "src/order.c-l"
static int version_inline_way(const order_t *o, const instance_t *v);
#line 292 "src/order.c-l"
static int version_way(const order_t *o, const instance_t *v);
#line 306 "src/order.c-l"
static void scan_needs(const emitter_t *e, piece_t *p, size_t first,
                       size_t last, const char *skip, int is_typedef);
#line 347 "src/order.c-l"
static void text_needs(piece_t *p, const strbuf_t *text, int is_typedef);
#line 362 "src/order.c-l"
static int decl_info(const emitter_t *e, piece_t *p, const node_t *d);
#line 436 "src/order.c-l"
static int item_info(const emitter_t *e, piece_t *p, const node_t *n);
#line 462 "src/order.c-l"
static piece_t *new_piece(order_t *o, piece_kind_t kind, size_t file);
#line 477 "src/order.c-l"
static void make_elems(order_t *o, size_t fi);
#line 503 "src/order.c-l"
static void add_versions(order_t *o, size_t fi, size_t index);
#line 538 "src/order.c-l"
static void make_pieces(order_t *o, size_t fi);
#line 614 "src/order.c-l"
static void start_at(emitter_t *e, size_t tok);
#line 626 "src/order.c-l"
static void start_with_comment(emitter_t *e, size_t tok);
#line 664 "src/order.c-l"
static void put_directive(emitter_t *e, size_t tok);
#line 669 "src/order.c-l"
static void put_item(emitter_t *e, node_t *n);
#line 675 "src/order.c-l"
static void put_func(emitter_t *e, node_t *n, int way);
#line 682 "src/order.c-l"
static void put_prototype(emitter_t *e, const node_t *n, int way);
#line 695 "src/order.c-l"
static void put_version(emitter_t *e, const instance_t *v, int prototype, int way);
#line 702 "src/order.c-l"
static void put_tentative(emitter_t *e, const node_t *d);
#line 720 "src/order.c-l"
static void put_group(order_t *o, const piece_t *p);
#line 736 "src/order.c-l"
static void put_group_prototypes(order_t *o, const piece_t *p);
#line 749 "src/order.c-l"
static void put_piece(order_t *o, piece_t *p);
#line 781 "src/order.c-l"
static int blocked(const order_t *o, const piece_t *p);
#line 814 "src/order.c-l"
static int put_sorted(order_t *o, int part, int section);
#line 865 "src/order.c-l"
static int header_directive(const cl_file_t *g, const token_t *t);
#line 875 "src/order.c-l"
static void put_extern(emitter_t *e, const node_t *d);
#line 910 "src/order.c-l"
static void prototype_sections(order_t *o);
#line 940 "src/order.c-l"
static int write_section(order_t *o, int section);
#line 1037 "src/order.c-l"
static int write_parts(order_t *o);
#line 1045 "src/order.c-l"
static int write_group(cl_file_t **files, size_t count, strbuf_t *out,
                       int *uses_rotate, int header, int library);
#line 1094 "src/order.c-l"
int emit_files(cl_file_t **files, size_t count, strbuf_t *out,
               int *uses_rotate, int library);
#line 1099 "src/order.c-l"
int emit_declarations(cl_file_t **files, size_t count, strbuf_t *out,
                      int *uses_rotate);
#line 1104 "src/order.c-l"
int emit_header(cl_file_t **files, size_t count, strbuf_t *out,
                int *uses_rotate);
#line 1152 "src/order.c-l"
static int reserved_define(const token_t *t);
#line 1160 "src/order.c-l"
static void hide(cl_file_t *f, size_t tok);
#line 1171 "src/order.c-l"
void emit_prelude(cl_file_t **files, size_t count, strbuf_t *out);
#line 85 "src/order.c-l"
static void *grow(void *items, size_t *cap, size_t item_size) {
    *cap = *cap ? *cap * 2 : 8;
    void *p = realloc(items, *cap * item_size);
    if (!p) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    return p;
}
#line 95 "src/order.c-l"
static char *dup_text(const char *s, size_t n) {
    char *c = malloc(n + 1);
    if (!c) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    memcpy(c, s, n);
    c[n] = '\0';
    return c;
}
#line 106 "src/order.c-l"
static int is_punct(const token_t *t, const char *text) {
    return t->kind == TOK_PUNCT && tok_is(t, text);
}
#line 110 "src/order.c-l"
static int is_name(const token_t *t, const char *text) {
    return t->kind == TOK_NAME && tok_is(t, text);
}
#line 114 "src/order.c-l"
static int is_name_char(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_';
}
#line 119 "src/order.c-l"
// The text token i is written as (a module's C name, ...).
static void tok_text(const emitter_t *e, size_t i, const char **s, size_t *n) {
    const char *r = token_replacement(e, i);
    if (r) {
        *s = r;
        *n = strlen(r);
    } else {
        *s = e->toks[i].start;
        *n = e->toks[i].len;
    }
}
#line 131 "src/order.c-l"
static void add_name(piece_t *p, const char *s, size_t n, int kind) {
    if (n == 0) return;
    if (p->name_count == p->name_cap) {
        p->names = grow(p->names, &p->name_cap, sizeof *p->names);
    }
    p->names[p->name_count].text = dup_text(s, n);
    p->names[p->name_count].kind = kind;
    p->name_count++;
}
#line 141 "src/order.c-l"
// Adds every name in text s (n chars) as a need.
static void add_needs(piece_t *p, const char *s, size_t n, int pointer) {
    if (memchr(s, '*', n)) pointer = 1;             // T is "point *"
    for (size_t i = 0; i < n; i++) {
        if (!is_name_char(s[i]) || (s[i] >= '0' && s[i] <= '9')) continue;
        size_t start = i;
        while (i < n && is_name_char(s[i])) i++;
        if (p->need_count == p->need_cap) {
            p->needs = grow(p->needs, &p->need_cap, sizeof *p->needs);
        }
        p->needs[p->need_count].text = dup_text(s + start, i - start);
        p->needs[p->need_count].pointer = pointer;
        p->need_count++;
    }
}
#line 157 "src/order.c-l"
// --- # lines ---

// Is # line t the directive `word` (#  ifdef X -> "ifdef")?
static int directive_is(const token_t *t, const char *word) {
    const char *c = t->start + 1;                    // after the #
    const char *end = t->start + t->len;
    while (c < end && (*c == ' ' || *c == '\t')) c++;
    size_t n = strlen(word);
    return (size_t)(end - c) >= n && memcmp(c, word, n) == 0 &&
           (c + n == end || !is_name_char(c[n]));
}
#line 169 "src/order.c-l"
static int opens_if(const token_t *t) {
    return directive_is(t, "if") || directive_is(t, "ifdef") ||
           directive_is(t, "ifndef");
}
#line 174 "src/order.c-l"
static int is_conditional(const token_t *t) {
    return opens_if(t) || directive_is(t, "elif") || directive_is(t, "else") ||
           directive_is(t, "elifdef") || directive_is(t, "elifndef") ||
           directive_is(t, "endif");
}
#line 180 "src/order.c-l"
// The name after the directive word: #define MAX 3 -> MAX. Sets *s, *n
// (n = 0 if there is none).
static void directive_arg(const token_t *t, const char **s, size_t *n) {
    const char *c = t->start + 1;
    const char *end = t->start + t->len;
    while (c < end && (*c == ' ' || *c == '\t')) c++;
    while (c < end && is_name_char(*c)) c++;          // the directive word
    while (c < end && (*c == ' ' || *c == '\t')) c++;
    *s = c;
    while (c < end && is_name_char(*c)) c++;
    *n = (size_t)(c - *s);
}
#line 193 "src/order.c-l"
// Notes a #define's name. Returns 1 if it was #defined before (then the
// new one must stay where it is written).
static int note_macro(order_t *o, const token_t *t) {
    const char *s;
    size_t n;
    directive_arg(t, &s, &n);
    for (size_t i = 0; i < o->macro_count; i++) {
        if (strlen(o->macros[i]) == n && memcmp(o->macros[i], s, n) == 0) return 1;
    }
    if (o->macro_count == o->macro_cap) {
        o->macros = grow(o->macros, &o->macro_cap, sizeof *o->macros);
    }
    o->macros[o->macro_count++] = dup_text(s, n);
    return 0;
}
#line 209 "src/order.c-l"
// Does # line t have to stay between the items around it? #pragma (it
// can change the code after it: #pragma pack), #undef, #line, and a
// #define of a name defined before.
static int is_pin(order_t *o, const token_t *t) {
    if (directive_is(t, "define")) return note_macro(o, t);
    if (directive_is(t, "pragma")) {
        const char *s;
        size_t n;
        directive_arg(t, &s, &n);
        return !(n == 4 && memcmp(s, "once", 4) == 0);
    }
    return directive_is(t, "undef") || directive_is(t, "line");
}
#line 223 "src/order.c-l"
// Is item n static (private): in a static { } block, or written with
// static before its name?
static int item_is_static(const token_t *toks, const node_t *n) {
    if (n->static_block) return 1;
    size_t end = n->kind == NODE_FUNC && n->name != NO_TOKEN ? n->name : n->last;
    for (size_t i = n->first; i < end; i++) {
        if (toks[i].kind == TOK_PUNCT && (tok_is(&toks[i], "(") ||
                                          tok_is(&toks[i], "{"))) {
            break;                       // not in ( ) or a struct body
        }
        if (is_name(&toks[i], "static")) return 1;
    }
    return 0;
}
#line 238 "src/order.c-l"
static int version_is_static(const instance_t *v) {
    return v->def->static_block ||
           item_is_static(v->owner->tokens.items, v->def->kids[0]);
}
#line 243 "src/order.c-l"
// Does the head of func (before its name) say inline?
static int head_has_inline(const token_t *toks, const node_t *func) {
    if (func->name == NO_TOKEN) return 0;
    for (size_t i = func->first; i < func->name; i++) {
        if (is_name(&toks[i], "inline") || is_name(&toks[i], "__inline") ||
            is_name(&toks[i], "__inline__")) {
            return 1;
        }
    }
    return 0;
}
#line 255 "src/order.c-l"
// Does func (in file g) use a private name of g's module? (Then a copy
// of it in a .h couldn't see that name.)
static int uses_private(const cl_file_t *g, const node_t *func) {
    if (!g->module) return 0;
    const token_t *toks = g->tokens.items;
    for (size_t i = func->first; i <= func->last; i++) {
        if (toks[i].kind == TOK_NAME && module_is_private(g, &toks[i])) return 1;
    }
    return 0;
}
#line 266 "src/order.c-l"
// How function func (in file g; is_static: written static or in a
// static { } block) is written, see emit_internal.h. One C file:
// static inline. For a C project (library / .h): static inline too, so
// the .h can have a copy, unless it uses private names: then one normal
// copy in the module's C code.
static int inline_way(const order_t *o, const cl_file_t *g, const node_t *func,
                      int is_static) {
    if (is_static || !head_has_inline(g->tokens.items, func)) return INLINE_AS_WRITTEN;
    if (!o->library && !o->header) return INLINE_STATIC;
    return uses_private(g, func) ? INLINE_ONE_COPY : INLINE_STATIC;
}
#line 278 "src/order.c-l"
static int item_inline_way(const order_t *o, size_t file, const node_t *n) {
    if (n->kind != NODE_FUNC) return INLINE_AS_WRITTEN;
    return inline_way(o, o->files[file], n,
                      item_is_static(o->files[file]->tokens.items, n));
}
#line 284 "src/order.c-l"
static int version_inline_way(const order_t *o, const instance_t *v) {
    if (v->def->kids[0]->kind != NODE_FUNC) return INLINE_AS_WRITTEN;
    return inline_way(o, v->owner, v->def->kids[0], version_is_static(v));
}
#line 289 "src/order.c-l"
// The same, and in a module's C code for a C project: a version of
// another module's generic is static (each C file that needs it makes
// its own; the other module's C code may not have it).
static int version_way(const order_t *o, const instance_t *v) {
    int way = version_inline_way(o, v);
    if (o->library && !o->header && v->def->kids[0]->kind == NODE_FUNC &&
        !version_is_static(v) && !same_module(v->owner, o->files[0])) {
        return INLINE_STATIC;                    // (writes "static ")
    }
    return way;
}
#line 301 "src/order.c-l"
// --- what a piece declares and uses ---

// The names used in tokens first .. last of e (not the ones in skip,
// indexed from first). Members (a.x) and declared names (int x;) are
// not uses.
static void scan_needs(const emitter_t *e, piece_t *p, size_t first,
                       size_t last, const char *skip, int is_typedef) {
    const token_t *toks = e->toks;
    int paren = 0;
    for (size_t i = first; i <= last; i++) {
        const token_t *t = &toks[i];
        if (is_punct(t, "(")) paren++;
        if (is_punct(t, ")")) paren--;
        if (t->kind != TOK_NAME || (skip && skip[i - first])) continue;
        const token_t *prev = i > first ? &toks[i - 1] : NULL;
        const token_t *next = i < last ? &toks[i + 1] : NULL;
        if (prev && (is_punct(prev, ".") || is_punct(prev, "->"))) continue;
        int tag = prev && (is_name(prev, "struct") || is_name(prev, "union") ||
                           is_name(prev, "enum"));
        if (tag && next && (is_punct(next, "{") || is_punct(next, ";"))) {
            continue;                    // struct x { ... }  /  struct x;
        }
        // a declared name: int x;  char *s,  int a[3]  (not a type)
        if (!tag && prev && next && (prev->kind == TOK_NAME || is_punct(prev, "*")) &&
            (is_punct(next, ";") || is_punct(next, ",") || is_punct(next, "[") ||
             is_punct(next, ":") || is_punct(next, "=") || is_punct(next, ")"))) {
            continue;
        }
        int pointer = paren > 0 || (tag && is_typedef);
        for (size_t k = i + 1; k <= last && !pointer; k++) {
            if (is_name(&toks[k], "const") || is_name(&toks[k], "volatile") ||
                is_name(&toks[k], "restrict")) {
                continue;
            }
            if (is_punct(&toks[k], "*")) pointer = 1;
            break;
        }
        const char *s;
        size_t n;
        tok_text(e, i, &s, &n);
        add_needs(p, s, n, pointer);
    }
}
#line 345 "src/order.c-l"
// The names used in C text (what a piece is written as): like
// scan_needs, on the text's own tokens.
static void text_needs(piece_t *p, const strbuf_t *text, int is_typedef) {
    token_list_t list = {0};
    quiet_errors++;
    int ok = lex("", text->data ? text->data : "", text->len, &list);
    quiet_errors--;
    if (ok && list.count > 1) {
        emitter_t on_text;
        memset(&on_text, 0, sizeof on_text);
        on_text.toks = list.items;
        scan_needs(&on_text, p, 0, list.count - 2, NULL, is_typedef);
    }
    token_list_free(&list);
}
#line 361 "src/order.c-l"
// Adds what declaration d declares and uses to p. Returns its part.
static int decl_info(const emitter_t *e, piece_t *p, const node_t *d) {
    const token_t *toks = e->toks;
    char *skip = calloc(d->last - d->first + 1, 1);
    if (!skip) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    int is_typedef = 0, has_body = 0;
    const char *s;
    size_t n;

    for (size_t i = d->first; i <= d->last; i++) {
        if (is_name(&toks[i], "typedef")) is_typedef = 1;
        int is_enum = is_name(&toks[i], "enum");
        if (!is_enum && !is_name(&toks[i], "struct") && !is_name(&toks[i], "union")) {
            continue;
        }
        size_t j = i + 1;
        size_t tag = NO_TOKEN;
        if (j <= d->last && toks[j].kind == TOK_NAME) tag = j++;
        if (j > d->last || !is_punct(&toks[j], "{")) continue;
        has_body = 1;
        if (tag != NO_TOKEN) {
            tok_text(e, tag, &s, &n);
            add_name(p, s, n, is_enum ? N_ENUM : N_TAG);
            skip[tag - d->first] = 1;
        }
        if (!is_enum) continue;
        // the constants: the first name of each part between commas
        int depth = 0, want = 1;
        for (size_t k = j + 1; k <= d->last; k++) {
            if (is_punct(&toks[k], "(") || is_punct(&toks[k], "{")) depth++;
            if (is_punct(&toks[k], ")")) depth--;
            if (is_punct(&toks[k], "}") && depth-- == 0) break;
            if (depth == 0 && is_punct(&toks[k], ",")) want = 1;
            if (depth == 0 && want && toks[k].kind == TOK_NAME) {
                tok_text(e, k, &s, &n);
                add_name(p, s, n, N_CONST);
                skip[k - d->first] = 1;
                want = 0;
            }
        }
    }

    int all_funcs = d->name_count > 0;
    for (size_t k = 0; k < d->name_count; k++) {
        size_t t = d->names[k];
        int func = !is_typedef && t < d->last && is_punct(&toks[t + 1], "(");
        if (!func) all_funcs = 0;
        tok_text(e, t, &s, &n);
        add_name(p, s, n, is_typedef ? N_TYPEDEF : func ? N_FUNC : N_VAR);
        skip[t - d->first] = 1;
    }
    if (d->flags & HAS_CLIKE) {
        // c-like types: the names its C uses (pair__int for [int]pair)
        emitter_t sub = *e;
        strbuf_t text = {0};
        sub.out = &text;
        sub.pos = toks[d->first].start;
        emit_node(&sub, (node_t *)d);
        text_needs(p, &text, is_typedef);
        strbuf_free(&text);
    } else {
        scan_needs(e, p, d->first, d->last, skip, is_typedef);
    }
    free(skip);

    if (is_typedef || has_body) return PART_TYPE;
    if (all_funcs) return PART_PROTO;
    return PART_VAR;
}
#line 434 "src/order.c-l"
// Adds what top-level item n declares and uses to p. Returns its part,
// or 0 if it is not written (a generic, a static { mark).
static int item_info(const emitter_t *e, piece_t *p, const node_t *n) {
    const char *s;
    size_t len;
    switch (n->kind) {
    case NODE_FUNC:
        if (n->name != NO_TOKEN) {
            tok_text(e, n->name, &s, &len);
            add_name(p, s, len, N_FUNC);
        }
        return PART_FUNC;
    case NODE_IMPORT:
    case NODE_MODULE:
        return PART_HEAD;
    case NODE_DECL:
        return decl_info(e, p, n);
    case NODE_GENERIC_DEF:
    case NODE_GENERIC_LINE:
    case NODE_STATIC_MARK:
        return 0;
    default:
        return PART_VAR;
    }
}
#line 460 "src/order.c-l"
// --- making the pieces ---

static piece_t *new_piece(order_t *o, piece_kind_t kind, size_t file) {
    if (o->piece_count == o->piece_cap) {
        o->pieces = grow(o->pieces, &o->piece_cap, sizeof *o->pieces);
    }
    piece_t *p = &o->pieces[o->piece_count++];
    memset(p, 0, sizeof *p);
    p->kind = kind;
    p->file = file;
    p->tok = NO_TOKEN;
    p->section = o->section;
    p->proto_section = o->section;
    return p;
}
#line 476 "src/order.c-l"
// The top level of file fi: its # lines and items, in order.
static void make_elems(order_t *o, size_t fi) {
    cl_file_t *f = o->files[fi];
    const token_t *toks = f->tokens.items;
    elem_t *el = NULL;
    size_t count = 0, cap = 0;
    size_t k = 0;
    for (size_t i = 0; i < f->tokens.count && toks[i].kind != TOK_EOF; i++) {
        elem_t x = {NO_TOKEN, NULL, 0};
        if (k < f->tree->kid_count && i == f->tree->kids[k]->first) {
            x.item = f->tree->kids[k];
            x.index = k;
            i = x.item->last;
            k++;
        } else if (toks[i].kind == TOK_DIRECTIVE) {
            x.tok = i;
        } else {
            continue;                    // extern "C" { } around code
        }
        if (count == cap) el = grow(el, &cap, sizeof *el);
        el[count++] = x;
    }
    o->elems[fi] = el;
    o->elem_count[fi] = count;
}
#line 502 "src/order.c-l"
// Version pieces for the versions file fi first uses in item `index`.
static void add_versions(order_t *o, size_t fi, size_t index) {
    cl_file_t *f = o->files[fi];
    for (size_t i = 0; i < f->instance_count; i++) {
        const instance_t *v = &f->instances[i];
        if (v->first_item != index || already_written(v->name)) continue;
        // declarations (a .h): not the versions of another module's
        // generics (their C code makes them static)
        if (o->header && v->def->kids[0]->kind == NODE_FUNC &&
            !same_module(v->owner, o->files[0])) {
            continue;
        }
        note_written(v->name);
        piece_t *p = new_piece(o, P_VERSION, fi);
        p->version = v;
        const node_t *item = v->def->kids[0];
        if (item->kind == NODE_FUNC) {
            add_name(p, v->name, strlen(v->name), N_FUNC);
            p->part = PART_FUNC;
            continue;
        }
        // (a typedef's version: any use needs it written first)
        add_name(p, v->name, strlen(v->name),
                 generic_is_typedef(v->owner, v->def) ? N_TYPEDEF : N_TAG);
        p->part = PART_TYPE;
        // the names its fields use, with T as its type
        emitter_t sub;
        strbuf_t text = {0};
        emitter_init(&sub, v->owner, &text);
        sub.no_line_marks = 1;
        emit_version(&sub, v, 0);
        text_needs(p, &text, 0);
        strbuf_free(&text);
    }
}
#line 538 "src/order.c-l"
static void make_pieces(order_t *o, size_t fi) {
    const emitter_t *e = &o->em[fi];
    elem_t *el = o->elems[fi];
    size_t count = o->elem_count[fi];
    for (size_t j = 0; j < count; j++) {
        if (el[j].item) {
            add_versions(o, fi, el[j].index);
            piece_t tmp;
            memset(&tmp, 0, sizeof tmp);
            int part = item_info(e, &tmp, el[j].item);
            if (part == 0) continue;
            piece_t *p = new_piece(o, P_ITEM, fi);
            tmp.section = p->section;
            tmp.proto_section = p->section;
            tmp.kind = P_ITEM;
            tmp.file = fi;
            tmp.tok = NO_TOKEN;
            tmp.item = el[j].item;
            tmp.part = part;
            *p = tmp;
            continue;
        }
        const token_t *t = &e->toks[el[j].tok];
        if (!opens_if(t)) {
            int pin = is_pin(o, t);
            if (pin) o->section = o->sections++;      // a new section
            piece_t *p = new_piece(o, P_DIRECTIVE, fi);
            p->tok = el[j].tok;
            p->part = PART_HEAD;
            p->pin = pin;
            continue;
        }
        // #if ... #endif: one piece
        size_t end = j;
        int depth = 0;
        for (; end < count; end++) {
            if (el[end].item) continue;
            const token_t *d = &e->toks[el[end].tok];
            if (opens_if(d)) depth++;
            if (directive_is(d, "endif") && --depth == 0) break;
        }
        if (end == count) end = count - 1;          // no #endif: to the end
        for (size_t k = j; k <= end; k++) {
            if (el[k].item) add_versions(o, fi, el[k].index);
        }
        piece_t tmp;
        memset(&tmp, 0, sizeof tmp);
        tmp.kind = P_GROUP;
        tmp.file = fi;
        tmp.tok = NO_TOKEN;
        tmp.first = j;
        tmp.last = end;
        tmp.part = PART_HEAD;
        for (size_t k = j; k <= end; k++) {
            if (!el[k].item) {
                const token_t *d = &e->toks[el[k].tok];
                if (directive_is(d, "define") || directive_is(d, "undef")) {
                    tmp.has_define = 1;
                }
                if (directive_is(d, "define")) note_macro(o, d);
                continue;
            }
            int part = item_info(e, &tmp, el[k].item);
            if (el[k].item->kind == NODE_FUNC) tmp.has_func = 1;
            if (part > tmp.part) tmp.part = part;
        }
        piece_t *p = new_piece(o, P_GROUP, fi);
        tmp.section = p->section;
        tmp.proto_section = p->section;
        *p = tmp;
        j = end;
    }
}
#line 612 "src/order.c-l"
// --- writing ---

static void start_at(emitter_t *e, size_t tok) {
    const token_t *t = &e->toks[tok];
    add_line_mark(e, t->line);
    for (unsigned c = 1; c < t->col && !e->no_line_marks; c++) {
        strbuf_add_str(e->out, " ");           // same column (C errors)
    }
    e->pos = t->start;
}
#line 623 "src/order.c-l"
// Like start_at, but with the comment lines right above token tok (not
// a comment at the end of the line before it, which belongs to that
// line): written with the item, so comments move along with it.
static void start_with_comment(emitter_t *e, size_t tok) {
    const token_t *t = &e->toks[tok];
    const char *from = e->src;
    unsigned line = 1;
    if (tok > 0) {
        const token_t *prev = &e->toks[tok - 1];
        const char *gap = prev->start + prev->len;
        const char *nl = gap < t->start ? memchr(gap, '\n', (size_t)(t->start - gap)) : NULL;
        if (!nl) {
            start_at(e, tok);
            return;
        }
        from = nl + 1;
        line = line_after(e, tok - 1) + 1;
    }
    // blank lines first: not needed
    for (;;) {
        const char *c = from;
        while (c < t->start && (*c == ' ' || *c == '\t' || *c == '\r')) c++;
        if (c < t->start && *c == '\n') {
            from = c + 1;
            line++;
        } else {
            break;
        }
    }
    int comment = 0;
    for (const char *c = from; c + 1 < t->start; c++) {
        if (c[0] == '/' && (c[1] == '*' || c[1] == '/')) comment = 1;
    }
    if (!comment) {
        start_at(e, tok);
        return;
    }
    add_line_mark(e, line);
    e->pos = from;                       // the comment, then the item
}
#line 664 "src/order.c-l"
static void put_directive(emitter_t *e, size_t tok) {
    start_with_comment(e, tok);
    copy_tokens(e, tok, tok + 1);
}
#line 669 "src/order.c-l"
static void put_item(emitter_t *e, node_t *n) {
    start_with_comment(e, n->first);
    emit_node(e, n);
}
#line 674 "src/order.c-l"
// A function's definition, written the way `way` says.
static void put_func(emitter_t *e, node_t *n, int way) {
    start_with_comment(e, n->first);
    if (way == INLINE_STATIC) strbuf_add_str(e->out, "static ");
    emit_node(e, n);
}
#line 681 "src/order.c-l"
// int f(int a) { ... }  ->  int f(int a);
static void put_prototype(emitter_t *e, const node_t *n, int way) {
    const node_t *body = n->kids[0];
    if (body->first == 0 || is_punct(&e->toks[body->first - 1], ";")) {
        return;                    // old-style: int f(a) int a; { ... }
    }
    start_at(e, n->first);
    if (way == INLINE_STATIC) strbuf_add_str(e->out, "static ");
    emit_head(e, (node_t *)n, way == INLINE_ONE_COPY ? DECL_NO_INLINE : 0);
    strbuf_add_str(e->out, ";");
}
#line 693 "src/order.c-l"
// Version v (a body, or with prototype 1 its prototype), the way `way`
// says.
static void put_version(emitter_t *e, const instance_t *v, int prototype, int way) {
    e->inline_way = way;
    emit_version(e, v, prototype);
    e->inline_way = INLINE_AS_WRITTEN;
}
#line 701 "src/order.c-l"
// int *p = &x, n = 1;  ->  int *p, n;
static void put_tentative(emitter_t *e, const node_t *d) {
    start_at(e, d->first);
    if (d->flags & NODE_CLIKE) {                 // from its type trees
        emit_decl(e, (node_t *)d, d->first, d->last + 1, DECL_NO_VALUES);
        return;
    }
    size_t next = d->first;
    for (size_t k = 0; k < d->kid_count; k++) {
        const node_t *v = d->kids[k];
        if (v->first == 0 || !is_punct(&e->toks[v->first - 1], "=")) continue;
        copy_tokens(e, next, v->first - 1);
        const token_t *end = &e->toks[v->last];
        e->pos = end->start + end->len;
        next = v->last + 1;
    }
    copy_tokens(e, next, d->last + 1);
}
#line 720 "src/order.c-l"
static void put_group(order_t *o, const piece_t *p) {
    emitter_t *e = &o->em[p->file];
    const elem_t *el = o->elems[p->file];
    for (size_t k = p->first; k <= p->last; k++) {
        if (!el[k].item) {
            put_directive(e, el[k].tok);
        } else if (el[k].item->kind == NODE_FUNC) {
            put_func(e, el[k].item, item_inline_way(o, p->file, el[k].item));
        } else if (el[k].item->kind != NODE_GENERIC_DEF &&
                   el[k].item->kind != NODE_STATIC_MARK) {
            put_item(e, el[k].item);
        }
    }
}
#line 735 "src/order.c-l"
// The #if lines of group p with the prototypes of its functions.
static void put_group_prototypes(order_t *o, const piece_t *p) {
    emitter_t *e = &o->em[p->file];
    const elem_t *el = o->elems[p->file];
    for (size_t k = p->first; k <= p->last; k++) {
        if (!el[k].item) {
            if (is_conditional(&e->toks[el[k].tok])) put_directive(e, el[k].tok);
        } else if (el[k].item->kind == NODE_FUNC &&
                   !(o->header && item_is_static(e->toks, el[k].item))) {
            put_prototype(e, el[k].item, item_inline_way(o, p->file, el[k].item));
        }
    }
}
#line 749 "src/order.c-l"
static void put_piece(order_t *o, piece_t *p) {
    emitter_t *e = &o->em[p->file];
    switch (p->kind) {
    case P_DIRECTIVE: put_directive(e, p->tok); break;
    case P_ITEM:
        if (p->item->kind == NODE_FUNC) {
            put_func(e, p->item, item_inline_way(o, p->file, p->item));
        } else {
            put_item(e, p->item);
        }
        break;
    case P_GROUP:     put_group(o, p); break;
    case P_VERSION:
        if (p->version->def->kids[0]->kind != NODE_FUNC && (o->header || o->library)) {
            // a struct version can be in several .h files: once only
            strbuf_add_str(e->out, "\n#ifndef ");
            strbuf_add_str(e->out, p->version->name);
            strbuf_add_str(e->out, "_DEFINED\n#define ");
            strbuf_add_str(e->out, p->version->name);
            strbuf_add_str(e->out, "_DEFINED");
            put_version(e, p->version, 0, INLINE_AS_WRITTEN);
            strbuf_add_str(e->out, "\n#endif");
        } else {
            put_version(e, p->version, 0, version_way(o, p->version));
        }
        break;
    }
    p->done = 1;
}
#line 779 "src/order.c-l"
// Does p use a name that a piece of the same part, not written yet,
// declares?
static int blocked(const order_t *o, const piece_t *p) {
    for (size_t i = 0; i < p->need_count; i++) {
        const need_t *need = &p->needs[i];
        for (size_t k = 0; k < o->piece_count; k++) {
            const piece_t *q = &o->pieces[k];
            if (q == p || q->part != p->part || q->section != p->section ||
                q->done || q->declared) {
                continue;
            }
            for (size_t m = 0; m < q->name_count; m++) {
                const name_t *nm = &q->names[m];
                if (strcmp(nm->text, need->text) != 0) continue;
                if (nm->kind == N_FUNC) continue;
                if (nm->kind == N_TAG && need->pointer) continue;
                // typedef struct x { ... } x;  the typedef x is the tag's
                // (written first as "typedef struct x x;"): a pointer to
                // it needs no more
                int own_tag = 0;
                for (size_t z = 0; z < q->name_count; z++) {
                    if (q->names[z].kind == N_TAG &&
                        strcmp(q->names[z].text, nm->text) == 0) {
                        own_tag = 1;
                    }
                }
                if (nm->kind == N_TYPEDEF && need->pointer && own_tag) continue;
                return 1;
            }
        }
    }
    return 0;
}
#line 813 "src/order.c-l"
// Writes the pieces of `part` in `section`, each after the ones it uses.
static int put_sorted(order_t *o, int part, int section) {
    for (;;) {
        piece_t *next = NULL, *first_left = NULL;
        for (size_t k = 0; k < o->piece_count && !next; k++) {
            piece_t *p = &o->pieces[k];
            if (p->part != part || p->section != section || p->done) continue;
            if (!first_left) first_left = p;
            if (!blocked(o, p)) next = p;
        }
        if (!first_left) return 1;
        if (!next && part == PART_TYPE) {
            strbuf_t names = {0};
            size_t shown = 0;
            for (size_t k = 0; k < o->piece_count; k++) {
                piece_t *p = &o->pieces[k];
                if (p->part != part || p->section != section || p->done ||
                    p->name_count == 0) {
                    continue;
                }
                if (shown++ == 4) break;
                if (names.len) strbuf_add_str(&names, ", ");
                strbuf_add_str(&names, p->names[0].text);
            }
            char msg[400];
            snprintf(msg, sizeof msg, "these types hold each other by value, "
                     "which C can't do: %s", names.data ? names.data : "?");
            strbuf_free(&names);
            emitter_t *e = &o->em[first_left->file];
            if (first_left->kind == P_ITEM) {
                emit_error(e, first_left->item->first, msg);
            } else {
                fprintf(stderr, "%s: error: %s\n", e->path, msg);
                e->failed = 1;
            }
            return 0;
        }
        if (!next) {
            // a cycle of variables: declare one first (without its value)
            if (first_left->kind == P_ITEM && !first_left->declared) {
                put_tentative(&o->em[first_left->file], first_left->item);
                first_left->declared = 1;
                continue;
            }
            next = first_left;
        }
        put_piece(o, next);
    }
}
#line 863 "src/order.c-l"
// In a .h: does # line t of file g belong there (#include, #define; not
// a private macro of g's module)?
static int header_directive(const cl_file_t *g, const token_t *t) {
    if (directive_is(t, "include")) return 1;
    if (!directive_is(t, "define")) return 0;
    token_t name = *t;
    name.kind = TOK_NAME;
    directive_arg(t, &name.start, &name.len);
    return !(g->module && module_is_private(g, &name));
}
#line 874 "src/order.c-l"
// extern int count;  for variable declaration d in a .h
static void put_extern(emitter_t *e, const node_t *d) {
    for (size_t i = d->first; i <= d->last; i++) {
        if (is_name(&e->toks[i], "extern")) {     // already a declaration
            put_item(e, (node_t *)d);
            return;
        }
    }
    add_line_mark(e, e->toks[d->first].line);
    e->pos = e->toks[d->first].start;
    if (d->flags & NODE_CLIKE) {                 // from its type trees
        emit_decl(e, (node_t *)d, d->first, d->last + 1, DECL_EXTERN | DECL_NO_VALUES);
        return;
    }
    strbuf_add_str(e->out, "extern ");
    size_t next = d->first;
    for (size_t i = d->first; i <= d->last; i++) {
        const node_t *v = NULL;                  // a value starts here: left out
        for (size_t k = 0; k < d->kid_count && !v; k++) {
            const node_t *kid = d->kids[k];
            if (kid->first == i && i > 0 && is_punct(&e->toks[i - 1], "=")) v = kid;
        }
        if (v) {
            copy_tokens(e, next, i - 1);
            const token_t *end = &e->toks[v->last];
            e->pos = end->start + end->len;
            next = v->last + 1;
            i = v->last;
            continue;
        }
    }
    copy_tokens(e, next, d->last + 1);
}
#line 908 "src/order.c-l"
// The section for each function's prototype: the first one where the
// types in its head are declared (usually 0: before all functions).
static void prototype_sections(order_t *o) {
    for (size_t k = 0; k < o->piece_count; k++) {
        piece_t *p = &o->pieces[k];
        if (p->kind != P_ITEM || p->item->kind != NODE_FUNC) continue;
        piece_t head;
        memset(&head, 0, sizeof head);
        scan_needs(&o->em[p->file], &head, p->item->first,
                   p->item->kids[0]->first - 1, NULL, 0);
        int s = 0;
        for (size_t i = 0; i < head.need_count; i++) {
            for (size_t m = 0; m < o->piece_count; m++) {
                const piece_t *q = &o->pieces[m];
                if (q->section <= s || q->section > p->section) continue;
                for (size_t n = 0; n < q->name_count; n++) {
                    int kind = q->names[n].kind;
                    // (a struct needs nothing: its typedef is in section 0)
                    if ((kind == N_TYPEDEF || kind == N_ENUM || kind == N_CONST) &&
                        strcmp(q->names[n].text, head.needs[i].text) == 0) {
                        s = q->section;
                    }
                }
            }
        }
        p->proto_section = s;
        for (size_t i = 0; i < head.need_count; i++) free(head.needs[i].text);
        free(head.needs);
    }
}
#line 939 "src/order.c-l"
// One section's parts (see order.h); a .h if o->header.
static int write_section(order_t *o, int section) {
    cl_file_t **files = o->files;
    int header = o->header;

    // its # line first (#pragma, ...), then 1. # lines, import / module
    for (size_t k = 0; k < o->piece_count; k++) {
        piece_t *p = &o->pieces[k];
        if (p->section == section && p->pin &&
            !(header && directive_is(&o->em[p->file].toks[p->tok], "line"))) {
            put_piece(o, p);
        }
    }
    for (size_t k = 0; k < o->piece_count; k++) {
        piece_t *p = &o->pieces[k];
        if (p->part != PART_HEAD || p->section != section || p->pin) continue;
        if (header && p->kind == P_ITEM) continue;      // import / module
        if (header && p->kind == P_DIRECTIVE &&
            !header_directive(o->files[p->file], &o->em[p->file].toks[p->tok])) {
            continue;
        }
        put_piece(o, p);
    }
    if (header == 1 && section == 0) {          // after the #include lines
        strbuf_add_str(o->out, "\n\n#ifdef __cplusplus\nextern \"C\" {\n#endif\n");
    }
    // 2. types: typedefs for every struct first, then sorted by use
    strbuf_add_str(o->out, "\n");
    if (section == 0) {
        for (size_t i = 0; i < o->count; i++) {
            if (files[i]->tag_forward.len) {
                strbuf_add(o->out, files[i]->tag_forward.data, files[i]->tag_forward.len);
            }
        }
        for (size_t k = 0; k < o->piece_count; k++) {
            piece_t *p = &o->pieces[k];
            if (p->kind == P_VERSION && p->part == PART_TYPE &&
                !generic_is_typedef(p->version->owner, p->version->def)) {
                emit_version_typedef(&o->em[p->file], p->version);
            }
        }
    }
    if (!put_sorted(o, PART_TYPE, section)) return 0;
    // 3. prototypes (in a .h only the public ones)
    for (size_t k = 0; k < o->piece_count; k++) {
        piece_t *p = &o->pieces[k];
        if (p->proto_section != section) continue;
        emitter_t *e = &o->em[p->file];
        int is_static = p->kind == P_ITEM ? item_is_static(e->toks, p->item) :
                        p->kind == P_VERSION ? version_is_static(p->version) : 0;
        if (header && is_static) continue;
        if (p->part == PART_PROTO) {
            put_piece(o, p);
        } else if (p->kind == P_ITEM && p->item->kind == NODE_FUNC) {
            put_prototype(e, p->item, item_inline_way(o, p->file, p->item));
        } else if (p->kind == P_VERSION && p->part == PART_FUNC) {
            put_version(e, p->version, 1, version_way(o, p->version));
        } else if (p->kind == P_GROUP && p->has_func && !p->has_define) {
            put_group_prototypes(o, p);          // (in a .h: the public ones)
        }
    }
    if (header) {
        // 4. the public variables, as extern declarations
        for (size_t k = 0; k < o->piece_count; k++) {
            piece_t *p = &o->pieces[k];
            if (p->part != PART_VAR || p->kind != P_ITEM || p->section != section) {
                continue;
            }
            emitter_t *e = &o->em[p->file];
            if (p->item->kind != NODE_DECL || item_is_static(e->toks, p->item)) continue;
            if (p->item->name_count == 0) put_item(e, p->item);
            else put_extern(e, p->item);
        }
        // 5. only the public inline functions, as static inline copies
        for (size_t k = 0; k < o->piece_count; k++) {
            piece_t *p = &o->pieces[k];
            if (p->part != PART_FUNC || p->section != section) continue;
            emitter_t *e = &o->em[p->file];
            if (p->kind == P_ITEM && p->item->kind == NODE_FUNC &&
                item_inline_way(o, p->file, p->item) == INLINE_STATIC) {
                put_func(e, p->item, INLINE_STATIC);
            } else if (p->kind == P_VERSION &&
                       version_inline_way(o, p->version) == INLINE_STATIC) {
                put_version(e, p->version, 0, INLINE_STATIC);
            }
        }
        return 1;
    }
    // 4. variables, sorted by use
    if (!put_sorted(o, PART_VAR, section)) return 0;
    // 5. function bodies
    for (size_t k = 0; k < o->piece_count; k++) {
        piece_t *p = &o->pieces[k];
        if (p->part == PART_FUNC && p->section == section) put_piece(o, p);
    }
    return 1;
}
#line 1037 "src/order.c-l"
static int write_parts(order_t *o) {
    prototype_sections(o);
    for (int s = 0; s < o->sections; s++) {
        if (!write_section(o, s)) return 0;
    }
    return 1;
}
#line 1045 "src/order.c-l"
static int write_group(cl_file_t **files, size_t count, strbuf_t *out,
                       int *uses_rotate, int header, int library) {
    order_t o;
    memset(&o, 0, sizeof o);
    o.files = files;
    o.count = count;
    o.out = out;
    o.header = header;
    o.library = library;
    o.sections = 1;                  // section 0: up to the first # pin
    o.em = calloc(count, sizeof *o.em);
    o.elems = calloc(count, sizeof *o.elems);
    o.elem_count = calloc(count, sizeof *o.elem_count);
    if (!o.em || !o.elems || !o.elem_count) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    for (size_t i = 0; i < count; i++) {
        if (emit_mark(files[i]) & HAS_ROTATE) *uses_rotate = 1;
        emitter_init(&o.em[i], files[i], out);
        o.em[i].no_line_marks = header;
        make_elems(&o, i);
        o.section = 0;               // each file starts in section 0
        make_pieces(&o, i);
    }

    int ok = write_parts(&o);
    strbuf_add_str(out, "\n");

    for (size_t i = 0; i < count; i++) {
        if (o.em[i].failed) ok = 0;
        free(o.elems[i]);
    }
    for (size_t k = 0; k < o.piece_count; k++) {
        piece_t *p = &o.pieces[k];
        for (size_t m = 0; m < p->name_count; m++) free(p->names[m].text);
        for (size_t m = 0; m < p->need_count; m++) free(p->needs[m].text);
        free(p->names);
        free(p->needs);
    }
    for (size_t i = 0; i < o.macro_count; i++) free(o.macros[i]);
    free(o.macros);
    free(o.pieces);
    free(o.em);
    free(o.elems);
    free(o.elem_count);
    return ok;
}
#line 1094 "src/order.c-l"
int emit_files(cl_file_t **files, size_t count, strbuf_t *out,
               int *uses_rotate, int library) {
    return write_group(files, count, out, uses_rotate, 0, library);
}
#line 1099 "src/order.c-l"
int emit_declarations(cl_file_t **files, size_t count, strbuf_t *out,
                      int *uses_rotate) {
    return write_group(files, count, out, uses_rotate, 2, 1);
}
#line 1104 "src/order.c-l"
int emit_header(cl_file_t **files, size_t count, strbuf_t *out,
                int *uses_rotate) {
    const cl_file_t *m = files[0];
    strbuf_add_str(out, "/* Module ");
    strbuf_add_str(out, m->module);
    strbuf_add_str(out, " (c-like) for C code: its types, its public functions"
                   "\n   and variables (not the static ones). Made by clc "
                   "-emit-h; don't edit. */\n");
    strbuf_t guard = {0};
    strbuf_add_str(&guard, "CL_MODULE_");
    for (const char *c = m->c_module; *c; c++) {
        char u = *c >= 'a' && *c <= 'z' ? (char)(*c - 'a' + 'A') : *c;
        strbuf_add(&guard, &u, 1);
    }
    strbuf_add_str(&guard, "_H");
    strbuf_add_str(out, "#ifndef ");
    strbuf_add_str(out, guard.data);
    strbuf_add_str(out, "\n#define ");
    strbuf_add_str(out, guard.data);
    strbuf_add_str(out, "\n\n" CL_BUILTIN_INCLUDES);   // bool, int32_t, ...

    // the modules it imports: their own .h (made the same way)
    for (size_t i = 0; i < count; i++) {
        for (size_t k = 0; k < files[i]->imp_count; k++) {
            const cl_file_t *im = files[i]->imp_modules[k];
            if (!im->module) continue;
            int seen = 0;
            for (size_t j = 0; j <= i && !seen; j++) {
                size_t end = j < i ? files[j]->imp_count : k;
                for (size_t q = 0; q < end; q++) {
                    if (files[j]->imp_modules[q] == im) seen = 1;
                }
            }
            if (seen) continue;
            strbuf_add_str(out, "#include \"");
            strbuf_add_str(out, im->module);
            strbuf_add_str(out, ".h\"\n");
        }
    }
    int ok = write_group(files, count, out, uses_rotate, 1, 1);

    strbuf_add_str(out, "\n#ifdef __cplusplus\n}\n#endif\n\n#endif\n");
    strbuf_free(&guard);
    return ok;
}
#line 1150 "src/order.c-l"
// Is t "#define _X" or "#undef _X" with a name C reserves for the system
// (_ and a capital letter, or __): _GNU_SOURCE, _FILE_OFFSET_BITS?
static int reserved_define(const token_t *t) {
    if (!directive_is(t, "define") && !directive_is(t, "undef")) return 0;
    const char *s;
    size_t n;
    directive_arg(t, &s, &n);
    return n > 1 && s[0] == '_' && (s[1] == '_' || (s[1] >= 'A' && s[1] <= 'Z'));
}
#line 1160 "src/order.c-l"
static void hide(cl_file_t *f, size_t tok) {
    if (!f->hidden) {
        f->hidden = calloc(f->tokens.count, 1);
        if (!f->hidden) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
    }
    f->hidden[tok] = 1;
}
#line 1171 "src/order.c-l"
void emit_prelude(cl_file_t **files, size_t count, strbuf_t *out) {
    for (size_t k = 0; k < count; k++) {
        cl_file_t *f = files[k];
        const token_t *toks = f->tokens.items;
        // the # lines before the file's first #include and first code
        // (#module, #import, #generic lines are skipped over)
        size_t i = 0;
        for (;;) {
            if (tok_is_hash(&toks[i], "module") || tok_is_hash(&toks[i], "import") ||
                tok_is_hash(&toks[i], "generic")) {
                unsigned line = toks[i].line;
                if (is_punct(&toks[i + 1], "(")) {           // #import ( ... )
                    while (toks[i].kind != TOK_EOF && !is_punct(&toks[i], ")")) i++;
                    if (toks[i].kind != TOK_EOF) i++;
                } else {
                    while (toks[i].kind != TOK_EOF && toks[i].line == line) i++;
                }
                continue;
            }
            if (toks[i].kind != TOK_DIRECTIVE || directive_is(&toks[i], "include")) break;
            size_t end = i;                          // one line, or a group
            int movable = reserved_define(&toks[i]);
            if (opens_if(&toks[i])) {
                int depth = 0;
                movable = 1;
                for (end = i; toks[end].kind == TOK_DIRECTIVE; end++) {
                    if (opens_if(&toks[end])) depth++;
                    else if (directive_is(&toks[end], "endif")) {
                        if (--depth == 0) break;
                    } else if (!is_conditional(&toks[end]) &&
                               !reserved_define(&toks[end])) {
                        movable = 0;                 // something else in it
                    }
                }
                if (toks[end].kind != TOK_DIRECTIVE) break;   // not closed here
            }
            if (movable) {
                for (size_t j = i; j <= end; j++) {
                    strbuf_add(out, toks[j].start, toks[j].len);
                    strbuf_add_str(out, "\n");
                    hide(f, j);
                }
            }
            i = end + 1;
        }
    }
}
