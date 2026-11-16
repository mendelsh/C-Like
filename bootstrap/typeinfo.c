#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>

#line 1 "src/typeinfo.c-l"
// What the names in a type tree mean, and what follows from that:
// typedefs, pointers, fields, the same type or not. See typeinfo.h.

#include "typeinfo.h"
#line 6 "src/typeinfo.c-l"
#include <stdio.h>
#line 7 "src/typeinfo.c-l"
#include <stdlib.h>
#line 8 "src/typeinfo.c-l"
#include <string.h>
#line 10 "src/typeinfo.c-l"
#include "generics.h"
#line 11 "src/typeinfo.c-l"
#include "parser.h"

#line 13 "src/typeinfo.c-l"
static int is_punct(const token_t *t, const char *text);
#line 17 "src/typeinfo.c-l"
static int is_name(const token_t *t, const char *text);
#line 21 "src/typeinfo.c-l"
static int same_text(const token_t *a, const token_t *b);
#line 25 "src/typeinfo.c-l"
static int is_open(const token_t *t);
#line 29 "src/typeinfo.c-l"
static int is_close(const token_t *t);
#line 33 "src/typeinfo.c-l"
static size_t match(const token_t *toks, size_t open);
#line 49 "src/typeinfo.c-l"
const char *module_c_name(const cl_file_t *f, size_t i);
#line 55 "src/typeinfo.c-l"
int is_c_name(const char *c, const char *module, const token_t *name);
#line 67 "src/typeinfo.c-l"
size_t seen_count(const cl_file_t *f);
#line 73 "src/typeinfo.c-l"
const cl_file_t *seen_file(const cl_file_t *f, size_t k);
#line 91 "src/typeinfo.c-l"
int plain_names_in(const cl_file_t *f, const cl_file_t *g);
#line 97 "src/typeinfo.c-l"
int find_tag(const cl_file_t *f, const token_t *tag,
             const cl_file_t **file, size_t *tok);
#line 121 "src/typeinfo.c-l"
size_t find_typedef(const cl_file_t *g, const token_t *t);
#line 139 "src/typeinfo.c-l"
const node_t *decl_of(const cl_file_t *g, size_t tok);
#line 148 "src/typeinfo.c-l"
const node_t *generic_def_of(const cl_file_t *g, size_t tok);
#line 158 "src/typeinfo.c-l"
int type_unknown(const type_t *t);
#line 182 "src/typeinfo.c-l"
static int module_type(const cl_file_t *f, size_t i, const cl_file_t **file,
                       size_t *tok);
#line 204 "src/typeinfo.c-l"
static int module_generic_struct(const cl_file_t *f, size_t i, type_t *t);
#line 244 "src/typeinfo.c-l"
static void resolve_base(type_t *t);
#line 294 "src/typeinfo.c-l"
static void resolve_generic(type_t *t);
#line 327 "src/typeinfo.c-l"
void type_resolve(type_t *t);
#line 341 "src/typeinfo.c-l"
const type_t *type_written(const cl_file_t *f, size_t first, size_t end);
#line 349 "src/typeinfo.c-l"
int type_read_decl(const cl_file_t *f, size_t first, size_t end, ty_decl_t *d);
#line 357 "src/typeinfo.c-l"
const type_t *type_of_name(const cl_file_t *f, size_t first, size_t end,
                        size_t name);
#line 370 "src/typeinfo.c-l"
const type_t *type_of_item(const cl_file_t *g, const node_t *item,
                        size_t name);
#line 380 "src/typeinfo.c-l"
static int is_tag_token(const cl_file_t *g, size_t tok);
#line 389 "src/typeinfo.c-l"
static const node_t *generic_typedef(const type_t *t);
#line 395 "src/typeinfo.c-l"
int type_is_typedef_name(const type_t *t);
#line 403 "src/typeinfo.c-l"
const type_t *type_typedef(const type_t *t);
#line 418 "src/typeinfo.c-l"
const type_t *type_real(const type_t *t);
#line 425 "src/typeinfo.c-l"
int type_is_pointer_like(const type_t *t);
#line 431 "src/typeinfo.c-l"
int type_is_function_pointer(const type_t *t);
#line 437 "src/typeinfo.c-l"
const type_t *type_pointee(const type_t *t);
#line 443 "src/typeinfo.c-l"
int type_depth(const type_t *t);
#line 450 "src/typeinfo.c-l"
const type_t *type_under(const type_t *t);
#line 457 "src/typeinfo.c-l"
const type_t *type_decay(const type_t *t);
#line 465 "src/typeinfo.c-l"
int type_is_array(const type_t *t);
#line 471 "src/typeinfo.c-l"
const type_t *type_slice_elem(const type_t *t);
#line 476 "src/typeinfo.c-l"
int type_is_slice(const type_t *t);
#line 480 "src/typeinfo.c-l"
const type_t *type_slice(const type_t *elem);
#line 487 "src/typeinfo.c-l"
const type_t *type_without_const(const type_t *t);
#line 499 "src/typeinfo.c-l"
const type_t *type_from_ctype(ctype_t c);
#line 513 "src/typeinfo.c-l"
const token_t *type_name_token(const type_t *t);
#line 518 "src/typeinfo.c-l"
static int same_name(const type_t *a, const type_t *b);
#line 530 "src/typeinfo.c-l"
int type_same(const type_t *a, const type_t *b, int c_types);
#line 590 "src/typeinfo.c-l"
int type_same_c(const type_t *a, const type_t *b);
#line 595 "src/typeinfo.c-l"
int type_same_named(const type_t *a, const type_t *b);
#line 603 "src/typeinfo.c-l"
int type_is_module_type(const type_t *t);
#line 619 "src/typeinfo.c-l"
int type_is_empty(const type_t *t);
#line 635 "src/typeinfo.c-l"
int type_takes_no_room(const type_t *t);
#line 643 "src/typeinfo.c-l"
int type_struct_body(const type_t *t, const cl_file_t **file, size_t *open,
                size_t *close);
#line 674 "src/typeinfo.c-l"
int type_param_index(const cl_file_t *g, const node_t *def, const type_t *t);
#line 683 "src/typeinfo.c-l"
int type_uses_param(const cl_file_t *g, const node_t *def, const type_t *t);
#line 699 "src/typeinfo.c-l"
const type_t *type_substitute(const cl_file_t *g, const node_t *def,
                         const type_t *const *args, const type_t *t);
#line 745 "src/typeinfo.c-l"
const type_t *type_field(const type_t *t, const token_t *field);
#line 775 "src/typeinfo.c-l"
int type_has_field(const type_t *t, const token_t *field);
#line 802 "src/typeinfo.c-l"
void type_text(const type_t *t, strbuf_t *out);
#line 810 "src/typeinfo.c-l"
void type_c_spelling(const type_t *t, strbuf_t *out);
#line 817 "src/typeinfo.c-l"
const type_t *type_read_param(const cl_file_t *g, size_t first, size_t end);
#line 13 "src/typeinfo.c-l"
static int is_punct(const token_t *t, const char *text) {
    return t->kind == TOK_PUNCT && tok_is(t, text);
}
#line 17 "src/typeinfo.c-l"
static int is_name(const token_t *t, const char *text) {
    return t->kind == TOK_NAME && tok_is(t, text);
}
#line 21 "src/typeinfo.c-l"
static int same_text(const token_t *a, const token_t *b) {
    return a->len == b->len && memcmp(a->start, b->start, a->len) == 0;
}
#line 25 "src/typeinfo.c-l"
static int is_open(const token_t *t) {
    return is_punct(t, "(") || is_punct(t, "[") || is_punct(t, "{");
}
#line 29 "src/typeinfo.c-l"
static int is_close(const token_t *t) {
    return is_punct(t, ")") || is_punct(t, "]") || is_punct(t, "}");
}
#line 33 "src/typeinfo.c-l"
static size_t match(const token_t *toks, size_t open) {
    int depth = 0;
    for (size_t i = open;; i++) {
        if (toks[i].kind == TOK_EOF) return i;
        if (is_open(&toks[i])) depth++;
        if (is_close(&toks[i]) && --depth == 0) return i;
    }
}
#line 42 "src/typeinfo.c-l"
// ------------------------------------------------------------------
// Names: what a file can see
// ------------------------------------------------------------------

// Token i's module C name (cl_module_...) if module renames gave it one,
// else NULL. (Other rewrites, like [point]pair -> pair__point, are not
// module names.)
const char *module_c_name(const cl_file_t *f, size_t i) {
    const char *c = f->replace ? f->replace[i] : NULL;
    return c && strncmp(c, "cl_module_", 10) == 0 ? c : NULL;
}
#line 54 "src/typeinfo.c-l"
// Is c the C name "cl_module_<module>_<name>"?
int is_c_name(const char *c, const char *module, const token_t *name) {
    size_t mlen = strlen(module);
    return strncmp(c, "cl_module_", 10) == 0 &&
           strncmp(c + 10, module, mlen) == 0 && c[10 + mlen] == '_' &&
           strlen(c + 11 + mlen) == name->len &&
           memcmp(c + 11 + mlen, name->start, name->len) == 0;
}
#line 63 "src/typeinfo.c-l"
// The files whose top-level names can be seen from f: f itself, the
// other files of its module (a folder module), the modules it imports
// (all their files), and its "..." C headers. seen_file(f, k) for k in
// 0 .. seen_count(f) - 1. (A header clc couldn't read has tree NULL.)
size_t seen_count(const cl_file_t *f) {
    size_t n = part_count(f) + f->header_count;
    for (size_t i = 0; i < f->imp_count; i++) n += part_count(f->imp_modules[i]);
    return n;
}
#line 73 "src/typeinfo.c-l"
const cl_file_t *seen_file(const cl_file_t *f, size_t k) {
    if (k == 0) return f;
    k--;
    for (size_t p = 0; p < part_count(f); p++) {      // f's module
        if (part_of(f, p) == f) continue;
        if (k == 0) return part_of(f, p);
        k--;
    }
    for (size_t i = 0; i < f->imp_count; i++) {
        size_t n = part_count(f->imp_modules[i]);
        if (k < n) return part_of(f->imp_modules[i], k);
        k -= n;
    }
    return f->headers[k];
}
#line 89 "src/typeinfo.c-l"
// Is g one of the files where f's plain names (no module prefix) are
// declared: f itself or one of its C headers?
int plain_names_in(const cl_file_t *f, const cl_file_t *g) {
    return g->tree && (g == f || g->is_header);
}
#line 95 "src/typeinfo.c-l"
// The definition of  struct / union / enum tag { ... }  seen from f: sets *file and
// *tag (the tag token in the definition). Returns 0 if not found.
int find_tag(const cl_file_t *f, const token_t *tag,
             const cl_file_t **file, size_t *tok) {
    for (size_t k = 0; k < seen_count(f); k++) {
        const cl_file_t *g = seen_file(f, k);
        if (!g->tree) continue;
        const token_t *toks = g->tokens.items;
        for (size_t i = 0; i < g->tree->kid_count; i++) {
            const node_t *d = g->tree->kids[i];
            if (d->kind != NODE_DECL) continue;
            for (size_t j = d->first; j + 2 <= d->last; j++) {
                if ((is_name(&toks[j], "struct") || is_name(&toks[j], "union") ||
                     is_name(&toks[j], "enum")) &&
                    same_text(&toks[j + 1], tag) && is_punct(&toks[j + 2], "{")) {
                    *file = g;
                    *tok = j + 1;
                    return 1;
                }
            }
        }
    }
    return 0;
}
#line 120 "src/typeinfo.c-l"
// The top-level typedef in g whose name has the text of t, or NO_TOKEN.
size_t find_typedef(const cl_file_t *g, const token_t *t) {
    const token_t *toks = g->tokens.items;
    for (size_t i = 0; i < g->tree->kid_count; i++) {
        const node_t *d = g->tree->kids[i];
        if (d->kind != NODE_DECL) continue;
        int is_typedef = 0;
        for (size_t j = d->first; j <= d->last; j++) {
            if (is_name(&toks[j], "typedef")) is_typedef = 1;
        }
        if (!is_typedef) continue;
        for (size_t k = 0; k < d->name_count; k++) {
            if (same_text(&toks[d->names[k]], t)) return d->names[k];
        }
    }
    return NO_TOKEN;
}
#line 138 "src/typeinfo.c-l"
// The top-level declaration in g that declares token tok, or NULL.
const node_t *decl_of(const cl_file_t *g, size_t tok) {
    for (size_t i = 0; i < g->tree->kid_count; i++) {
        const node_t *d = g->tree->kids[i];
        if (d->kind == NODE_DECL && tok >= d->first && tok <= d->last) return d;
    }
    return NULL;
}
#line 147 "src/typeinfo.c-l"
// The generic ([T] ...) in g whose definition holds token tok, or NULL.
const node_t *generic_def_of(const cl_file_t *g, size_t tok) {
    for (size_t i = 0; g->tree && i < g->tree->kid_count; i++) {
        const node_t *d = g->tree->kids[i];
        if (d->kind == NODE_GENERIC_DEF && tok >= d->first && tok <= d->last) return d;
    }
    return NULL;
}
#line 156 "src/typeinfo.c-l"
// Is t not known: NULL, typeof(x), a struct clc can't find (also a
// pointer to one, a slice of one)? FILE is known, by its name.
int type_unknown(const type_t *t) {
    while (t && (t->kind == TY_POINTER || t->kind == TY_ARRAY || t->kind == TY_SLICE)) {
        t = t->elem;
    }
    if (!t) return 1;
    if (t->kind == TY_VALUE) return 0;               // [int, 4]: the 4
    if (t->kind == TY_GENERIC) {                     // [int]hash.eq: known
        const cl_file_t *o;
        return !t->def_file && !(t->file && generic_lookup(t->file, t->name, 0, &o));
    }
    if (t->kind != TY_BASE || t->def_file || t->text) return 0;
    if (t->base == T_NAMED) return 1;
    if (t->base != T_UNKNOWN) return 0;
    return !(t->file && t->name != NO_TOKEN && t->tag == TAG_NONE);
}
#line 174 "src/typeinfo.c-l"
// ------------------------------------------------------------------
// What a type's names mean
// ------------------------------------------------------------------

// A module type named by token i of f (bitset.t, or t with a C name
// from module renames): sets *file and *tok to where it is declared.
// Returns 1 if found, 0 if i is no module name, -1 if it is one, but
// not a type.
static int module_type(const cl_file_t *f, size_t i, const cl_file_t **file,
                       size_t *tok) {
    const char *c = module_c_name(f, i);
    if (!c) return 0;
    for (size_t k = 0; k < seen_count(f); k++) {
        const cl_file_t *m = seen_file(f, k);
        if (!m->module) continue;
        for (size_t j = 0; j < m->top_count; j++) {
            if (m->top_is_type[j] &&
                is_c_name(c, m->c_module, &m->tokens.items[m->top[j]])) {
                *file = m;
                *tok = m->top[j];
                return 1;
            }
        }
    }
    return -1;
}
#line 201 "src/typeinfo.c-l"
// A plain List inside a #generic module (token i of f, not [..]List and
// not its definition) is the generic struct with the module's type
// names, [Type]List: makes t that. Returns 0 if i is not one.
static int module_generic_struct(const cl_file_t *f, size_t i, type_t *t) {
    const token_t *toks = f->tokens.items;
    if (toks[i].kind != TOK_NAME || (i > 0 && is_punct(&toks[i - 1], "]")) ||
        is_punct(&toks[i + 1], "{")) {
        return 0;
    }
    const cl_file_t *owner;
    const node_t *def = generic_in(f, &toks[i], 1, &owner);
    if (!def || !def->module_generic) return 0;
    t->kind = TY_GENERIC;
    t->base = T_NAMED;
    t->def_file = owner;
    t->def_tok = generic_name_token(owner, def);
    t->arg_count = def->name_count;
    t->args = calloc(def->name_count ? def->name_count : 1, sizeof *t->args);
    if (!t->args) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    for (size_t k = 0; k < def->name_count; k++) {   // Type: the module's T
        type_t *p = ty_base(T_NAMED);
        p->kind = TY_PARAM;
        p->file = owner;
        p->name = p->first = p->def_tok = def->names[k];
        p->end = p->first + 1;
        p->index = k;
        p->def_file = owner;
        t->args[k] = p;
    }
    return 1;
}
#line 236 "src/typeinfo.c-l"
// What a BASE's name means:
//   struct / union / enum tag       ->  its definition
//   bitset.t, t (a module type)
//   t (a typedef at the top of f or of one of its headers)
//   tag (a struct / union / enum name without the word struct)
//   uint64_t, size_t, ...           ->  standard (platform facts)
//   anything else                   ->  not known (FILE: but it has a
//                                       name)
static void resolve_base(type_t *t) {
    const cl_file_t *f = t->file;
    if (!f || t->base != T_NAMED || t->def_file) return;   // int, typeof(x)
    const token_t *toks = f->tokens.items;
    size_t i = t->name;
    t->base = T_UNKNOWN;                             // until it is found
    if (i == NO_TOKEN) {                             // struct { ... }
        if (t->body != NO_TOKEN) {
            t->base = T_NAMED;
            t->def_file = f;
        }
        return;
    }
    if (module_generic_struct(f, i, t)) return;      // List: [Type]List
    if (t->tag != TAG_NONE) {
        if (t->body != NO_TOKEN) {                   // defined right here
            t->def_file = f;
            t->def_tok = i;
        } else {
            find_tag(f, &toks[i], &t->def_file, &t->def_tok);
        }
        if (t->def_file) t->base = T_NAMED;
        return;
    }
    int m = module_type(f, i, &t->def_file, &t->def_tok);
    if (m) {
        if (m > 0) t->base = T_NAMED;
        return;
    }
    for (size_t k = 0; k < seen_count(f); k++) {     // f, then its headers
        const cl_file_t *g = seen_file(f, k);
        if (!plain_names_in(f, g)) continue;
        size_t td = find_typedef(g, &toks[i]);
        if (td != NO_TOKEN) {
            t->base = T_NAMED;
            t->def_file = g;
            t->def_tok = td;
            return;
        }
    }
    // point  ->  struct point { ... }  (struct names work without "struct")
    if (find_tag(f, &toks[i], &t->def_file, &t->def_tok)) {
        t->base = T_NAMED;
        return;
    }
    t->base = std_type(&toks[i]).base;               // uint64_t, size_t, ...
}
#line 292 "src/typeinfo.c-l"
// [int, char *]record: its generic struct. Not known if record is not
// one (or takes another number of types).
static void resolve_generic(type_t *t) {
    for (size_t k = 0; k < t->arg_count; k++) type_resolve(t->args[k]);
    const cl_file_t *owner;
    const node_t *def = generic_lookup(t->file, t->name, 1, &owner);
    if (!def) return;
    if (t->arg_count < def->name_count || t->arg_names) {
        // named ones in their place ([int, shrink = 4]), the rest: defaults
        const type_t *types[MAX_TYPE_PARAMS];
        if (!generic_place_args(t->file, t->args, t->arg_names, t->arg_count,
                                owner, def, types, NULL)) {
            return;
        }
        type_t **args = calloc(def->name_count, sizeof *args);
        if (!args) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        for (size_t k = 0; k < def->name_count; k++) args[k] = (type_t *)types[k];
        t->args = args;
        t->arg_count = def->name_count;
        t->arg_names = NULL;
    } else if (t->arg_count != def->name_count) {
        return;
    }
    t->def_file = owner;
    t->def_tok = generic_name_token(owner, def);
    if (owner == cl_slices && def == slice_generic("slice")) {   // T[..]
        t->kind = TY_SLICE;
        t->elem = t->args[0];
    }
}
#line 326 "src/typeinfo.c-l"
// Fills in what the names in tree t mean (def_file, def_tok).
void type_resolve(type_t *t) {
    for (; t; t = t->elem) {
        for (size_t k = 0; k < t->param_count; k++) type_resolve(t->params[k].type);
        if (t->kind == TY_GENERIC && !t->def_file) resolve_generic(t);
        else if (t->kind == TY_BASE) resolve_base(t);
    }
}
#line 335 "src/typeinfo.c-l"
// ------------------------------------------------------------------
// Reading types (the reader of typetree.h, then resolve)
// ------------------------------------------------------------------

// A type written without a name (toks[first .. end-1]): int, char *,
// [int]pair, int[..], void (*)(int). NULL if clc can't read it.
const type_t *type_written(const cl_file_t *f, size_t first, size_t end) {
    type_t *t = ty_read_type(f, generic_def_of(f, first), first, end);
    type_resolve(t);
    return t;
}
#line 347 "src/typeinfo.c-l"
// The declaration in tokens first .. end - 1 of f: a tree for each name.
// Returns 0 if clc can't read it. (ty_decl_free when done.)
int type_read_decl(const cl_file_t *f, size_t first, size_t end, ty_decl_t *d) {
    if (!ty_read_decl(f, generic_def_of(f, first), first, end, d)) return 0;
    for (size_t k = 0; k < d->count; k++) type_resolve(d->names[k].type);
    return 1;
}
#line 355 "src/typeinfo.c-l"
// The type of the name at token `name`, declared in tokens
// first .. end - 1 of f. NULL if clc can't read the declaration.
const type_t *type_of_name(const cl_file_t *f, size_t first, size_t end,
                        size_t name) {
    ty_decl_t d;
    const type_t *t = NULL;
    if (!type_read_decl(f, first, end, &d)) return NULL;
    for (size_t k = 0; k < d.count; k++) {
        if (d.names[k].name == name) t = d.names[k].type;
    }
    ty_decl_free(&d);
    return t;
}
#line 369 "src/typeinfo.c-l"
// The same for a top-level item (a function: its head, up to the {).
const type_t *type_of_item(const cl_file_t *g, const node_t *item,
                        size_t name) {
    size_t end = item->kind == NODE_FUNC ? item->kids[0]->first : item->last + 1;
    return type_of_name(g, item->first, end, name);
}
#line 376 "src/typeinfo.c-l"
// ------------------------------------------------------------------
// Typedefs, pointers, slices
// ------------------------------------------------------------------

static int is_tag_token(const cl_file_t *g, size_t tok) {
    const token_t *toks = g->tokens.items;
    return tok > 0 && (is_name(&toks[tok - 1], "struct") ||
                       is_name(&toks[tok - 1], "union") ||
                       is_name(&toks[tok - 1], "enum"));
}
#line 387 "src/typeinfo.c-l"
// Is t a typedef's name (not a struct / union / enum)?
// [int]ptr_to with [T] typedef T *ptr_to;: its generic, or NULL.
static const node_t *generic_typedef(const type_t *t) {
    if (!t || t->kind != TY_GENERIC || !t->def_file || t->def_tok == NO_TOKEN) return NULL;
    const node_t *def = generic_def_of(t->def_file, t->def_tok);
    return def && generic_is_typedef(t->def_file, def) ? def : NULL;
}
#line 395 "src/typeinfo.c-l"
int type_is_typedef_name(const type_t *t) {
    if (generic_typedef(t)) return 1;
    return t && t->kind == TY_BASE && t->def_file && t->def_tok != NO_TOKEN &&
           !is_tag_token(t->def_file, t->def_tok);
}
#line 401 "src/typeinfo.c-l"
// What typedef name t is, one step: typedef node_t *list;  -> node_t *.
// NULL if clc can't read the typedef.
const type_t *type_typedef(const type_t *t) {
    const node_t *g = generic_typedef(t);
    if (g) {                                         // [int]ptr_to: int *
        const node_t *item = g->kids[0];
        const type_t *raw = type_of_name(t->def_file, item->first, item->last + 1,
                                         t->def_tok);
        return type_substitute(t->def_file, g, (const type_t *const *)t->args, raw);
    }
    const node_t *d = decl_of(t->def_file, t->def_tok);
    if (!d) return NULL;
    return type_of_name(t->def_file, d->first, d->last + 1, t->def_tok);
}
#line 416 "src/typeinfo.c-l"
// What a typedef really is: u64 -> unsigned long, bitset.t -> uint64_t,
// list -> node_t *. A struct / union / enum stays as it is.
const type_t *type_real(const type_t *t) {
    for (int guard = 0; type_is_typedef_name(t) && guard < 32; guard++) {
        t = type_typedef(t);
    }
    return t;
}
#line 425 "src/typeinfo.c-l"
int type_is_pointer_like(const type_t *t) {
    return t && (t->kind == TY_POINTER || t->kind == TY_ARRAY);
}
#line 429 "src/typeinfo.c-l"
// Is t a pointer to a function, written out: void (*)(int)? (Like a
// function's name it counts as a value, not as a pointer.)
int type_is_function_pointer(const type_t *t) {
    return t && t->kind == TY_POINTER && t->elem && t->elem->kind == TY_FUNC;
}
#line 435 "src/typeinfo.c-l"
// What t points to (or its elements: int a[3]), through typedefs: *p,
// p[0]. NULL if t is not a pointer.
const type_t *type_pointee(const type_t *t) {
    t = type_real(t);
    return type_is_pointer_like(t) && !type_is_function_pointer(t) ? t->elem : NULL;
}
#line 442 "src/typeinfo.c-l"
// How many * deep t is (arrays count, and a typedef's *): char *s -> 1.
int type_depth(const type_t *t) {
    int n = 0;
    for (const type_t *e = type_pointee(t); e && n < 64; e = type_pointee(e)) n++;
    return n;
}
#line 449 "src/typeinfo.c-l"
// The type under t's * (no typedef steps): bitset.t ** -> bitset.t.
const type_t *type_under(const type_t *t) {
    while (type_is_pointer_like(t) && !type_is_function_pointer(t)) t = t->elem;
    return t;
}
#line 455 "src/typeinfo.c-l"
// As a value an array is a pointer to its first element, and a function
// a pointer to it (also as parameters: int a[], int f(int)).
const type_t *type_decay(const type_t *t) {
    if (t && (t->kind == TY_ARRAY || t->kind == TY_FUNC)) {
        return ty_pointer(t->kind == TY_ARRAY ? t->elem : t);
    }
    return t;
}
#line 464 "src/typeinfo.c-l"
// Is t an array (int a[3]; not a pointer)?
int type_is_array(const type_t *t) {
    t = type_real(t);
    return t && t->kind == TY_ARRAY;
}
#line 470 "src/typeinfo.c-l"
// Slices: elem[..]. Its element type, or NULL if t is not a slice.
const type_t *type_slice_elem(const type_t *t) {
    t = type_real(t);
    return t && t->kind == TY_SLICE ? t->elem : NULL;
}
#line 476 "src/typeinfo.c-l"
int type_is_slice(const type_t *t) {
    return type_slice_elem(t) != NULL;
}
#line 480 "src/typeinfo.c-l"
const type_t *type_slice(const type_t *elem) {
    if (type_unknown(elem) || !slice_generic("slice")) return NULL;
    return ty_slice(elem);
}
#line 485 "src/typeinfo.c-l"
// t without const and volatile, on any level (a generic's T is never
// const).
const type_t *type_without_const(const type_t *t) {
    if (!t || t->kind == TY_FUNC) return t;
    const type_t *e = type_is_pointer_like(t) || t->kind == TY_SLICE
        ? type_without_const(t->elem) : t->elem;
    if (e == t->elem && !t->quals) return t;
    type_t *c = ty_copy(t);
    c->elem = (type_t *)e;
    c->quals = 0;
    return c;
}
#line 498 "src/typeinfo.c-l"
// A type from ctypes.c (a literal's, a standard type) as a tree.
const type_t *type_from_ctype(ctype_t c) {
    if (c.base == T_UNKNOWN) return NULL;
    type_t *t = c.name ? ty_named(c.base, c.name) : ty_base(c.base);
    if (c.depth) {                   // "hi": an array of char (its slice
        t->quals |= TQ_CONST;        // is const char[..])
        return ty_array(t);
    }
    return t;
}
#line 509 "src/typeinfo.c-l"
// ------------------------------------------------------------------
// The same type?
// ------------------------------------------------------------------

const token_t *type_name_token(const type_t *t) {
    return t->file && t->name != NO_TOKEN ? &t->file->tokens.items[t->name] : NULL;
}
#line 517 "src/typeinfo.c-l"
// Do a and b have the same name (uint64_t, FILE, or both none)?
static int same_name(const type_t *a, const type_t *b) {
    const token_t *na = type_name_token(a), *nb = type_name_token(b);
    const char *sa = na ? na->start : a->text, *sb = nb ? nb->start : b->text;
    size_t la = na ? na->len : a->text ? strlen(a->text) : 0;
    size_t lb = nb ? nb->len : b->text ? strlen(b->text) : 0;
    return la == lb && (la == 0 || memcmp(sa, sb, la) == 0);
}
#line 526 "src/typeinfo.c-l"
// Are a and b the same type? With c_types as C sees it: size_t and
// unsigned long are one type (a typedef only gives it another name);
// without, they must be written with the same names. const is not
// looked at.
int type_same(const type_t *a, const type_t *b, int c_types) {
    if (c_types) {
        a = type_real(a);
        b = type_real(b);
    }
    if (!a || !b) return 0;
    if (type_is_pointer_like(a) || type_is_pointer_like(b)) {
        return type_is_pointer_like(a) && type_is_pointer_like(b) &&
               type_same(a->elem, b->elem, c_types);
    }
    if (a->kind != b->kind) return 0;
    switch (a->kind) {
    case TY_BASE:
        if (a->def_file || b->def_file) {
            return a->def_file == b->def_file && a->def_tok == b->def_tok &&
                   (a->def_tok != NO_TOKEN || a->body == b->body);
        }
        if (a->base != b->base || a->base == T_NAMED) return 0;
        if (a->base == T_UNKNOWN) {                  // FILE and FILE
            return !type_unknown(a) && !type_unknown(b) && same_name(a, b);
        }
        return c_types || same_name(a, b);
    case TY_PARAM:
        return a->def_file == b->def_file && a->def_tok == b->def_tok;
    case TY_VALUE: {                                 // [int, 4]: the same text
        strbuf_t x = {0}, y = {0};
        ty_value_text(a, 1, &x);
        ty_value_text(b, 1, &y);
        int same = x.len == y.len && (!x.len || memcmp(x.data, y.data, x.len) == 0);
        strbuf_free(&x);
        strbuf_free(&y);
        return same;
    }
    case TY_GENERIC:                                 // [int]pair, [long]pair
        if (!a->def_file || a->def_file != b->def_file || a->def_tok != b->def_tok ||
            a->arg_count != b->arg_count) {
            return 0;
        }
        for (size_t i = 0; i < a->arg_count; i++) {
            if (!type_same(a->args[i], b->args[i], 1)) return 0;
        }
        return 1;
    case TY_SLICE:
        return type_same(a->elem, b->elem, 1);
    case TY_FUNC:
        if (a->param_count != b->param_count || a->variadic != b->variadic ||
            !type_same(a->elem, b->elem, c_types)) {
            return 0;
        }
        for (size_t i = 0; i < a->param_count; i++) {
            if (!type_same(type_decay(a->params[i].type), type_decay(b->params[i].type), c_types)) {
                return 0;
            }
        }
        return 1;
    default:
        return 0;
    }
}
#line 590 "src/typeinfo.c-l"
int type_same_c(const type_t *a, const type_t *b) {
    return type_same(a, b, 0) || type_same(a, b, 1);
}
#line 594 "src/typeinfo.c-l"
// Are a and b the same struct / union / enum / typedef, under their *?
int type_same_named(const type_t *a, const type_t *b) {
    a = type_under(a);
    b = type_under(b);
    return a && b && a->def_file && a->kind != TY_PARAM && b->kind != TY_PARAM &&
           a->def_file == b->def_file && a->def_tok == b->def_tok;
}
#line 602 "src/typeinfo.c-l"
// Is t one of its module's types (then x.name() looks in that module)?
int type_is_module_type(const type_t *t) {
    t = type_under(t);
    if (!t || (t->kind != TY_BASE && t->kind != TY_GENERIC) || !t->def_file ||
        !t->def_file->module) {
        return 0;
    }
    for (size_t i = 0; i < t->def_file->top_count; i++) {
        if (t->def_file->top[i] == t->def_tok && t->def_file->top_is_type[i]) return 1;
    }
    return 0;
}
#line 615 "src/typeinfo.c-l"
// ------------------------------------------------------------------
// Structs and their fields, generics' type names
// ------------------------------------------------------------------

int type_is_empty(const type_t *t) {
    t = type_real(t);
    if (!t || (t->kind != TY_BASE && t->kind != TY_GENERIC)) return 0;
    if (t->kind == TY_BASE && t->base != T_NAMED) return 0;
    if (t->tag == TAG_UNION || t->tag == TAG_ENUM) return 0;
    const cl_file_t *g;
    size_t open, close;
    if (!type_struct_body(t, &g, &open, &close)) return 0;
    if (!is_name(&g->tokens.items[open - 1], "struct") &&
        !(open >= 2 && is_name(&g->tokens.items[open - 2], "struct"))) {
        return 0;                                    // (a union, an enum)
    }
    size_t pos = open + 1, ff, fe;
    return !ty_next_field(g, &pos, &ff, &fe);
}
#line 635 "src/typeinfo.c-l"
int type_takes_no_room(const type_t *t) {
    const type_t *r = type_real(t);
    if (r && r->kind == TY_POINTER) return type_is_empty(r->elem);
    return type_is_empty(t);
}
#line 641 "src/typeinfo.c-l"
// The { body } of struct type t (through typedefs): sets *file, *open,
// *close.
int type_struct_body(const type_t *t, const cl_file_t **file, size_t *open,
                size_t *close) {
    t = type_real(t);
    if (!t) return 0;
    const cl_file_t *g;
    size_t o;
    if (t->kind == TY_SLICE) {                       // s.ptr, s.len
        const node_t *def = slice_generic("slice");
        if (!def) return 0;
        g = cl_slices;
        o = generic_name_token(g, def) + 1;
    } else if ((t->kind == TY_BASE || t->kind == TY_GENERIC) && t->def_file) {
        g = t->def_file;
        if (t->def_tok == NO_TOKEN) {                // struct { ... } here
            if (t->body == NO_TOKEN || t->tag == TAG_ENUM) return 0;
            o = t->body;
        } else {                                     // struct tag { ... }
            if (t->def_tok > 0 && is_name(&g->tokens.items[t->def_tok - 1], "enum")) return 0;
            o = t->def_tok + 1;
        }
    } else {
        return 0;
    }
    if (!is_punct(&g->tokens.items[o], "{")) return 0;
    *file = g;
    *open = o;
    *close = match(g->tokens.items, o);
    return 1;
}
#line 673 "src/typeinfo.c-l"
// Which of def's type names t is (T, written alone), or -1.
int type_param_index(const cl_file_t *g, const node_t *def, const type_t *t) {
    if (!def || !t || t->kind != TY_PARAM || t->def_file != g ||
        t->index >= def->name_count || def->names[t->index] != t->def_tok) {
        return -1;
    }
    return (int)t->index;
}
#line 682 "src/typeinfo.c-l"
// Does t use one of def's type names (T, T *, [T]pair, T[..])?
int type_uses_param(const cl_file_t *g, const node_t *def, const type_t *t) {
    for (; t; t = t->elem) {
        if (type_param_index(g, def, t) >= 0) return 1;
        for (size_t i = 0; i < t->arg_count; i++) {
            if (type_uses_param(g, def, t->args[i])) return 1;
        }
        for (size_t i = 0; i < t->param_count; i++) {
            if (type_uses_param(g, def, t->params[i].type)) return 1;
        }
    }
    return 0;
}
#line 696 "src/typeinfo.c-l"
// t with def's type names replaced by args: T -> int, T * -> int *,
// [T]pair -> [int]pair, T[..] -> int[..]. NULL if a type it needs is
// not known.
const type_t *type_substitute(const cl_file_t *g, const node_t *def,
                         const type_t *const *args, const type_t *t) {
    if (!t || !def || !type_uses_param(g, def, t)) return t;
    int k = type_param_index(g, def, t);
    if (k >= 0) {
        const type_t *r = args[k];
        if (r && (t->quals & ~r->quals)) {           // const T
            type_t *c = ty_copy(r);
            c->quals |= t->quals;
            r = c;
        }
        return r;
    }
    type_t *c = ty_copy(t);
    if (t->elem) {
        c->elem = (type_t *)type_substitute(g, def, args, t->elem);
        if (!c->elem) return NULL;
    }
    if (t->arg_count) {
        c->args = calloc(t->arg_count, sizeof *c->args);
        if (!c->args) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        for (size_t i = 0; i < t->arg_count; i++) {
            c->args[i] = (type_t *)type_substitute(g, def, args, t->args[i]);
            if (!c->args[i]) return NULL;
        }
    }
    if (t->param_count) {
        c->params = calloc(t->param_count, sizeof *c->params);
        if (!c->params) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        for (size_t i = 0; i < t->param_count; i++) {
            c->params[i] = t->params[i];
            c->params[i].type = (type_t *)type_substitute(g, def, args, t->params[i].type);
            if (!c->params[i].type) return NULL;
        }
    }
    return c;
}
#line 743 "src/typeinfo.c-l"
// The type of field `field` of struct type t (NULL if none). For a
// generic struct ([int]pair) its type names become its types.
const type_t *type_field(const type_t *t, const token_t *field) {
    const cl_file_t *g;
    size_t open, close;
    if (!type_struct_body(t, &g, &open, &close)) return NULL;

    const token_t *toks = g->tokens.items;
    const type_t *ft = NULL;
    size_t pos = open + 1, first, end;
    while (!ft && ty_next_field(g, &pos, &first, &end)) {
        ty_decl_t d;
        if (!type_read_decl(g, first, end, &d)) continue;
        for (size_t k = 0; k < d.count; k++) {
            size_t name = d.names[k].name;
            if (name != NO_TOKEN && same_text(&toks[name], field)) ft = d.names[k].type;
        }
        ty_decl_free(&d);
    }
    t = type_real(t);
    if (ft && t->kind == TY_SLICE) {                 // T *ptr: int *ptr
        const type_t *args[1] = {t->elem};
        return type_substitute(cl_slices, slice_generic("slice"), args, ft);
    }
    if (ft && t->kind == TY_GENERIC) {
        return type_substitute(t->def_file, generic_def_of(t->def_file, t->def_tok),
                          (const type_t *const *)t->args, ft);
    }
    return ft;
}
#line 774 "src/typeinfo.c-l"
// Does struct type t have a field with the text of `field`?
int type_has_field(const type_t *t, const token_t *field) {
    const cl_file_t *g;
    size_t open, close;
    if (!type_struct_body(t, &g, &open, &close)) return 0;
    const token_t *toks = g->tokens.items;
    size_t part = open + 1;
    for (size_t i = open + 1; i <= close; i++) {
        if (i < close && is_open(&toks[i])) {
            i = match(toks, i);
            continue;
        }
        if (i == close || is_punct(&toks[i], ";") || is_punct(&toks[i], ",")) {
            size_t name = declarator_name(toks, part, i);
            if (name != NO_TOKEN && same_text(&toks[name], field)) return 1;
            part = i + 1;
        }
    }
    return 0;
}
#line 795 "src/typeinfo.c-l"
// ------------------------------------------------------------------
// Types as text
// ------------------------------------------------------------------

// Writes t for people: "int", "unsigned long *", "uint64_t",
// "struct point", "bitset.t", "int[..]", "[int]pair", "int (*)[3]",
// "?" (not known). An array is shown as the pointer it is as a value.
void type_text(const type_t *t, strbuf_t *out) {
    if (!t) strbuf_add_str(out, "?");
    else ty_print(type_decay(t), NULL, TY_MEANT, out);
}
#line 807 "src/typeinfo.c-l"
// How type t is written in C, for a generic's version: "int", "char *",
// "const char *", "uint64_t", "struct point", "cl_module_bitset_t",
// "pair__int", "int[3]".
void type_c_spelling(const type_t *t, strbuf_t *out) {
    if (!t) strbuf_add_str(out, "?");
    else ty_print(t, NULL, TY_C | TY_MEANT | TY_QUALS, out);
}
#line 815 "src/typeinfo.c-l"
// One parameter (tokens first .. end - 1 of g), as it is inside the
// function: int a[] is a pointer.
const type_t *type_read_param(const cl_file_t *g, size_t first, size_t end) {
    ty_name_t p;
    if (!ty_read_param(g, generic_def_of(g, first), first, end, &p)) return NULL;
    type_resolve(p.type);
    return type_decay(p.type);
}
