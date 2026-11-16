#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>

#line 1 "src/derive.c-l"
// A hash and an equality for any type: see derive.h.

#include "derive.h"
#line 5 "src/derive.c-l"
#include <stdio.h>
#line 6 "src/derive.c-l"
#include <stdlib.h>
#line 7 "src/derive.c-l"
#include <string.h>
#line 9 "src/derive.c-l"
#include "generics.h"
#line 10 "src/derive.c-l"
#include "typeinfo.h"
#line 11 "src/derive.c-l"
#include "typetree.h"

#line 24 "src/derive.c-l"
typedef struct {
    cl_file_t *f;              // gets the versions
    const instance_t *v;
    const cl_file_t *o;        // the generic's module file
    const node_t *call;
    size_t item;
    int failed;
} derive_t;
#line 74 "src/derive.c-l"
typedef enum { K_BAD, K_INT, K_FLOAT, K_PTR, K_STR, K_STRUCT, K_ARRAY, K_SLICE } kind_t;
#line 162 "src/derive.c-l"
// For each named field of struct type t: calls back with its type and
// its name. Returns 0 if t's fields can't be read.
typedef void (*field_fn)(derive_t *d, const type_t *ft, const char *name, void *ctx);
#line 211 "src/derive.c-l"
typedef struct {
    const char *v;            // the struct value (C text)
    strbuf_t acc;             // the hash so far
} hash_ctx_t;
#line 303 "src/derive.c-l"
typedef struct {
    const char *a, *b;
    strbuf_t acc;
    int count;
} eq_ctx_t;
#line 13 "src/derive.c-l"
int derive_kind(const cl_file_t *f, const node_t *n);
#line 33 "src/derive.c-l"
static void fail(derive_t *d, const type_t *t, const char *why);
#line 48 "src/derive.c-l"
static void own_name(const derive_t *d, const char *name, strbuf_t *out);
#line 58 "src/derive.c-l"
static void own_version(derive_t *d, const char *name, const type_t *t,
                        strbuf_t *out);
#line 77 "src/derive.c-l"
static kind_t kind_of(const type_t *t, const char **why);
#line 146 "src/derive.c-l"
static void array_size(const type_t *t, strbuf_t *out);
#line 157 "src/derive.c-l"
static void hash_value(derive_t *d, const type_t *t, const char *v, const char *seed,
                       strbuf_t *out);
#line 159 "src/derive.c-l"
static void eq_values(derive_t *d, const type_t *t, const char *a, const char *b,
                      strbuf_t *out);
#line 166 "src/derive.c-l"
static int each_field(derive_t *d, const type_t *t, field_fn fn, void *ctx);
#line 216 "src/derive.c-l"
static void hash_field(derive_t *d, const type_t *ft, const char *name, void *p);
#line 230 "src/derive.c-l"
static void hash_value(derive_t *d, const type_t *t, const char *v, const char *seed,
                       strbuf_t *out);
#line 309 "src/derive.c-l"
static void eq_field(derive_t *d, const type_t *ft, const char *name, void *p);
#line 327 "src/derive.c-l"
static void eq_values(derive_t *d, const type_t *t, const char *a, const char *b,
                      strbuf_t *out);
#line 397 "src/derive.c-l"
static void cmp_values(derive_t *d, const type_t *t, const char *a, const char *b,
                       const char *r, strbuf_t *out);
#line 527 "src/derive.c-l"
int derive_text(cl_file_t *f, const instance_t *v, const node_t *n,
                char *const *args, strbuf_t *out);
#line 13 "src/derive.c-l"
int derive_kind(const cl_file_t *f, const node_t *n) {
    if (n->kind != NODE_CALL || n->kid_count < 1) return 0;
    const node_t *callee = n->kids[0];
    if (callee->kind != NODE_NAME) return 0;
    const token_t *t = &f->tokens.items[callee->first];
    if (tok_is(t, "__clc_hash")) return 1;
    if (tok_is(t, "__clc_eq")) return 2;
    if (tok_is(t, "__clc_cmp")) return 3;
    return 0;
}
#line 33 "src/derive.c-l"
static void fail(derive_t *d, const type_t *t, const char *why) {
    if (d->failed) return;
    d->failed = 1;
    // where it is needed: the first item of the program that uses it
    const cl_file_t *g = d->f;
    const token_t *at = &g->tokens.items[g->tree->kids[d->item]->first];
    strbuf_t ts = {0};
    type_text(t, &ts);
    fprintf(stderr, "%s:%u:%u: error: can't make a hash or == for %s: %s; give "
            "your own functions instead\n", g->path, at->line, at->col,
            ts.data ? ts.data : "?", why);
    strbuf_free(&ts);
}
#line 47 "src/derive.c-l"
// One of the module's own names in C: cl_module_std_hash_u64.
static void own_name(const derive_t *d, const char *name, strbuf_t *out) {
    if (d->o->module) {
        strbuf_add_str(out, "cl_module_");
        strbuf_add_str(out, d->o->c_module);
        strbuf_add_str(out, "_");
    }
    strbuf_add_str(out, name);
}
#line 57 "src/derive.c-l"
// The version of the module's generic `name` for type t: its C name.
static void own_version(derive_t *d, const char *name, const type_t *t,
                        strbuf_t *out) {
    token_t tok = {TOK_NAME, name, strlen(name), 0, 0, NULL};
    const cl_file_t *owner;
    const node_t *def = generic_in(d->o, &tok, 0, &owner);
    if (!def) {
        char msg[128];
        snprintf(msg, sizeof msg, "its module has no generic %s", name);
        fail(d, t, msg);
        return;
    }
    const type_t *args[MAX_TYPE_PARAMS] = {t};
    for (size_t k = 1; k < def->name_count && k < MAX_TYPE_PARAMS; k++) args[k] = t;
    strbuf_add_str(out, generic_version(d->f, owner, def, args, d->item));
}
#line 76 "src/derive.c-l"
// What t is, for hashing. *why: for K_BAD.
static kind_t kind_of(const type_t *t, const char **why) {
    t = type_real(t);
    if (!t) {
        *why = "clc doesn't know this type";
        return K_BAD;
    }
    switch (t->kind) {
    case TY_POINTER: {
        const type_t *e = type_real(t->elem);
        if (e && e->kind == TY_BASE && e->base == T_CHAR) return K_STR;
        return K_PTR;
    }
    case TY_ARRAY:
        if (t->first + 2 >= t->end) {
            *why = "an array with no size";
            return K_BAD;
        }
        return K_ARRAY;
    case TY_SLICE:
        return K_SLICE;
    case TY_GENERIC:
        return K_STRUCT;
    case TY_FUNC:
        *why = "a function is not a value";
        return K_BAD;
    case TY_PARAM:
        *why = "a generic's type name";
        return K_BAD;
    case TY_VALUE:
        *why = "a number is not a type";
        return K_BAD;
    case TY_BASE:
        break;
    }
    switch (t->base) {
    case T_VOID:
        *why = "void has no value";
        return K_BAD;
    case T_FLOAT:
    case T_DOUBLE:
    case T_LDOUBLE:
        return K_FLOAT;
    case T_UNKNOWN:
        *why = "clc doesn't know this type";
        return K_BAD;
    case T_NAMED:
        break;
    default:
        return K_INT;                              // bool, char, ints
    }
    tag_kind_t tag = t->tag;
    if (tag == TAG_NONE && t->def_file && t->def_tok != NO_TOKEN && t->def_tok > 0) {
        const token_t *kw = &t->def_file->tokens.items[t->def_tok - 1];
        if (tok_is(kw, "struct")) tag = TAG_STRUCT;
        else if (tok_is(kw, "union")) tag = TAG_UNION;
        else if (tok_is(kw, "enum")) tag = TAG_ENUM;
    }
    if (tag == TAG_ENUM) return K_INT;
    if (tag == TAG_UNION) {
        *why = "a union (clc can't tell which of its fields is in use)";
        return K_BAD;
    }
    if (tag == TAG_STRUCT) return K_STRUCT;
    *why = "clc can't find what this type is";
    return K_BAD;
}
#line 144 "src/derive.c-l"
// An array's size, as C text: int a[N + 1] -> "N + 1" (with the C names
// of module names).
static void array_size(const type_t *t, strbuf_t *out) {
    t = type_real(t);
    const cl_file_t *g = t->file;
    for (size_t i = t->first + 1; i + 1 < t->end; i++) {
        const char *r = g->replace ? g->replace[i] : NULL;
        if (out->len) strbuf_add_str(out, " ");
        if (r) strbuf_add_str(out, r);
        else strbuf_add(out, g->tokens.items[i].start, g->tokens.items[i].len);
    }
}
#line 166 "src/derive.c-l"
static int each_field(derive_t *d, const type_t *t, field_fn fn, void *ctx) {
    const type_t *real = type_real(t);
    const cl_file_t *g;
    size_t open, close;
    if (!real || !type_struct_body(real, &g, &open, &close)) {
        fail(d, t, "clc can't find the struct's fields");
        return 0;
    }
    size_t pos = open + 1, ff, fe;
    while (!d->failed && ty_next_field(g, &pos, &ff, &fe)) {
        ty_decl_t decl;
        if (!type_read_decl(g, ff, fe, &decl)) {
            fail(d, t, "clc can't read one of its fields");
            return 0;
        }
        for (size_t k = 0; k < decl.count && !d->failed; k++) {
            size_t name = decl.names[k].name;
            if (name == NO_TOKEN) {
                if (decl.base->body != NO_TOKEN) {
                    fail(d, t, "it has a struct or union with no name inside");
                }
                continue;                          // int : 3;  (padding)
            }
            const token_t *nt = &g->tokens.items[name];
            const type_t *ft = type_field(real, nt);
            if (!ft) {
                fail(d, t, "clc can't tell the type of one of its fields");
                break;
            }
            if (type_takes_no_room(ft)) continue;     // left out in C
            char *fname = malloc(nt->len + 1);
            if (!fname) {
                fprintf(stderr, "clc: out of memory\n");
                exit(1);
            }
            memcpy(fname, nt->start, nt->len);
            fname[nt->len] = '\0';
            fn(d, ft, fname, ctx);
            free(fname);
        }
        ty_decl_free(&decl);
    }
    return !d->failed;
}
#line 216 "src/derive.c-l"
static void hash_field(derive_t *d, const type_t *ft, const char *name, void *p) {
    hash_ctx_t *c = p;
    strbuf_t v = {0}, out = {0};
    strbuf_add_str(&v, "(");
    strbuf_add_str(&v, c->v);
    strbuf_add_str(&v, ").");
    strbuf_add_str(&v, name);
    hash_value(d, ft, v.data, c->acc.data, &out);
    strbuf_free(&c->acc);
    c->acc = out;
    strbuf_free(&v);
}
#line 229 "src/derive.c-l"
// The hash of value v (C text, an lvalue of type t), from seed.
static void hash_value(derive_t *d, const type_t *t, const char *v, const char *seed,
                       strbuf_t *out) {
    const char *why = "";
    switch (kind_of(t, &why)) {
    case K_BAD:
        fail(d, t, why);
        return;
    case K_INT:
    case K_PTR:
    case K_FLOAT:
    case K_STR: {
        kind_t k = kind_of(t, &why);
        if (k == K_STR) {
            own_name(d, "str", out);
            strbuf_add_str(out, "(");
            strbuf_add_str(out, v);
        } else {
            own_name(d, "u64", out);
            strbuf_add_str(out, "(");
            if (k == K_FLOAT) {
                own_name(d, "float_bits", out);
                strbuf_add_str(out, "((double)(");
                strbuf_add_str(out, v);
                strbuf_add_str(out, "))");
            } else {
                strbuf_add_str(out, k == K_PTR ? "(uint64_t)(uintptr_t)(" : "(uint64_t)(");
                strbuf_add_str(out, v);
                strbuf_add_str(out, ")");
            }
        }
        strbuf_add_str(out, ", ");
        strbuf_add_str(out, seed);
        strbuf_add_str(out, ")");
        return;
    }
    case K_ARRAY: {                                // [E]of_n(v, N, seed)
        const type_t *a = type_real(t);
        own_version(d, "of_n", a->elem, out);
        strbuf_add_str(out, "(");
        strbuf_add_str(out, v);
        strbuf_add_str(out, ", ");
        array_size(a, out);
        strbuf_add_str(out, ", ");
        strbuf_add_str(out, seed);
        strbuf_add_str(out, ")");
        return;
    }
    case K_SLICE: {                                // its length, then items
        const type_t *e = type_slice_elem(t);
        own_version(d, "of_n", e, out);
        strbuf_add_str(out, "((");
        strbuf_add_str(out, v);
        strbuf_add_str(out, ").ptr, (");
        strbuf_add_str(out, v);
        strbuf_add_str(out, ").len, ");
        own_name(d, "u64", out);
        strbuf_add_str(out, "((");
        strbuf_add_str(out, v);
        strbuf_add_str(out, ").len, ");
        strbuf_add_str(out, seed);
        strbuf_add_str(out, "))");
        return;
    }
    case K_STRUCT: {
        hash_ctx_t c = {v, {0}};
        strbuf_add_str(&c.acc, seed);
        if (each_field(d, t, hash_field, &c)) strbuf_add_str(out, c.acc.data);
        strbuf_free(&c.acc);
        return;
    }
    }
}
#line 309 "src/derive.c-l"
static void eq_field(derive_t *d, const type_t *ft, const char *name, void *p) {
    eq_ctx_t *c = p;
    strbuf_t a = {0}, b = {0};
    strbuf_add_str(&a, "(");
    strbuf_add_str(&a, c->a);
    strbuf_add_str(&a, ").");
    strbuf_add_str(&a, name);
    strbuf_add_str(&b, "(");
    strbuf_add_str(&b, c->b);
    strbuf_add_str(&b, ").");
    strbuf_add_str(&b, name);
    if (c->count++) strbuf_add_str(&c->acc, " && ");
    eq_values(d, ft, a.data, b.data, &c->acc);
    strbuf_free(&a);
    strbuf_free(&b);
}
#line 326 "src/derive.c-l"
// a == b for two values (C text, lvalues) of type t.
static void eq_values(derive_t *d, const type_t *t, const char *a, const char *b,
                      strbuf_t *out) {
    const char *why = "";
    switch (kind_of(t, &why)) {
    case K_BAD:
        fail(d, t, why);
        return;
    case K_INT:
    case K_PTR:
    case K_FLOAT:
        strbuf_add_str(out, "((");
        strbuf_add_str(out, a);
        strbuf_add_str(out, ") == (");
        strbuf_add_str(out, b);
        strbuf_add_str(out, "))");
        return;
    case K_STR:
        own_name(d, "str_eq", out);
        strbuf_add_str(out, "(");
        strbuf_add_str(out, a);
        strbuf_add_str(out, ", ");
        strbuf_add_str(out, b);
        strbuf_add_str(out, ")");
        return;
    case K_ARRAY: {
        const type_t *r = type_real(t);
        own_version(d, "eq_n", r->elem, out);
        strbuf_add_str(out, "(");
        strbuf_add_str(out, a);
        strbuf_add_str(out, ", ");
        strbuf_add_str(out, b);
        strbuf_add_str(out, ", ");
        array_size(r, out);
        strbuf_add_str(out, ")");
        return;
    }
    case K_SLICE: {
        const type_t *e = type_slice_elem(t);
        strbuf_add_str(out, "((");
        strbuf_add_str(out, a);
        strbuf_add_str(out, ").len == (");
        strbuf_add_str(out, b);
        strbuf_add_str(out, ").len && ");
        own_version(d, "eq_n", e, out);
        strbuf_add_str(out, "((");
        strbuf_add_str(out, a);
        strbuf_add_str(out, ").ptr, (");
        strbuf_add_str(out, b);
        strbuf_add_str(out, ").ptr, (");
        strbuf_add_str(out, a);
        strbuf_add_str(out, ").len))");
        return;
    }
    case K_STRUCT: {
        eq_ctx_t c = {a, b, {0}, 0};
        if (each_field(d, t, eq_field, &c)) {
            strbuf_add_str(out, c.count ? "(" : "true");
            if (c.count) {
                strbuf_add_str(out, c.acc.data);
                strbuf_add_str(out, ")");
            }
        }
        strbuf_free(&c.acc);
        return;
    }
    }
}
#line 395 "src/derive.c-l"
// a < b: -1, a > b: 1, else 0, for two values (C text, lvalues) of type
// t; r: an int variable the expression may use (for a struct's fields).
static void cmp_values(derive_t *d, const type_t *t, const char *a, const char *b,
                       const char *r, strbuf_t *out) {
    const char *why = "";
    switch (kind_of(t, &why)) {
    case K_BAD:
        fail(d, t, why);
        return;
    case K_INT:
    case K_PTR:
    case K_FLOAT:
        strbuf_add_str(out, "((");
        strbuf_add_str(out, a);
        strbuf_add_str(out, ") < (");
        strbuf_add_str(out, b);
        strbuf_add_str(out, ") ? -1 : (");
        strbuf_add_str(out, a);
        strbuf_add_str(out, ") > (");
        strbuf_add_str(out, b);
        strbuf_add_str(out, ") ? 1 : 0)");
        return;
    case K_STR:
        own_name(d, "str_cmp", out);
        strbuf_add_str(out, "(");
        strbuf_add_str(out, a);
        strbuf_add_str(out, ", ");
        strbuf_add_str(out, b);
        strbuf_add_str(out, ")");
        return;
    case K_ARRAY: {                              // item by item
        const type_t *rt = type_real(t);
        own_version(d, "cmp_n", rt->elem, out);
        strbuf_add_str(out, "(");
        strbuf_add_str(out, a);
        strbuf_add_str(out, ", ");
        array_size(rt, out);
        strbuf_add_str(out, ", ");
        strbuf_add_str(out, b);
        strbuf_add_str(out, ", ");
        array_size(rt, out);
        strbuf_add_str(out, ")");
        return;
    }
    case K_SLICE: {                              // item by item, then length
        const type_t *e = type_slice_elem(t);
        own_version(d, "cmp_n", e, out);
        strbuf_add_str(out, "((");
        strbuf_add_str(out, a);
        strbuf_add_str(out, ").ptr, (");
        strbuf_add_str(out, a);
        strbuf_add_str(out, ").len, (");
        strbuf_add_str(out, b);
        strbuf_add_str(out, ").ptr, (");
        strbuf_add_str(out, b);
        strbuf_add_str(out, ").len)");
        return;
    }
    case K_STRUCT: {
        // the first field that differs decides: a nested struct through
        // [F]cmp (its own r)
        size_t count = 0;
        const type_t *real = type_real(t);
        const cl_file_t *g;
        size_t open, close;
        if (!real || !type_struct_body(real, &g, &open, &close)) {
            fail(d, t, "clc can't find the struct's fields");
            return;
        }
        size_t pos = open + 1, ff, fe;
        strbuf_t expr = {0};
        while (!d->failed && ty_next_field(g, &pos, &ff, &fe)) {
            ty_decl_t decl;
            if (!type_read_decl(g, ff, fe, &decl)) {
                fail(d, t, "clc can't read one of its fields");
                break;
            }
            for (size_t k = 0; k < decl.count && !d->failed; k++) {
                size_t nm = decl.names[k].name;
                if (nm == NO_TOKEN) continue;
                const token_t *nt = &g->tokens.items[nm];
                const type_t *ft = type_field(real, nt);
                if (!ft || type_takes_no_room(ft)) continue;
                strbuf_t fa = {0}, fb = {0}, one = {0};
                strbuf_add_str(&fa, "(");
                strbuf_add_str(&fa, a);
                strbuf_add_str(&fa, ").");
                strbuf_add(&fa, nt->start, nt->len);
                strbuf_add_str(&fb, "(");
                strbuf_add_str(&fb, b);
                strbuf_add_str(&fb, ").");
                strbuf_add(&fb, nt->start, nt->len);
                const char *why2 = "";
                if (kind_of(ft, &why2) == K_STRUCT) {
                    own_version(d, "cmp", ft, &one);
                    strbuf_add_str(&one, "(&");
                    strbuf_add_str(&one, fa.data);
                    strbuf_add_str(&one, ", &");
                    strbuf_add_str(&one, fb.data);
                    strbuf_add_str(&one, ")");
                } else {
                    cmp_values(d, ft, fa.data, fb.data, r, &one);
                }
                if (count++) strbuf_add_str(&expr, " : ");
                strbuf_add_str(&expr, "(");
                strbuf_add_str(&expr, r);
                strbuf_add_str(&expr, " = ");
                strbuf_add_str(&expr, one.data ? one.data : "0");
                strbuf_add_str(&expr, ") != 0 ? ");
                strbuf_add_str(&expr, r);
                strbuf_free(&fa);
                strbuf_free(&fb);
                strbuf_free(&one);
            }
            ty_decl_free(&decl);
        }
        if (!d->failed) {
            strbuf_add_str(out, "(");
            if (count) {
                strbuf_add_str(out, expr.data);
                strbuf_add_str(out, " : 0");
            } else {
                strbuf_add_str(out, "0");
            }
            strbuf_add_str(out, ")");
        }
        strbuf_free(&expr);
        return;
    }
    }
}
#line 527 "src/derive.c-l"
int derive_text(cl_file_t *f, const instance_t *v, const node_t *n,
                char *const *args, strbuf_t *out) {
    derive_t d = {f, v, v->owner, n, v->first_item, 0};
    int kind = derive_kind(v->owner, n);
    const token_t *at = &v->owner->tokens.items[n->first];
    size_t want = kind == 3 ? 4 : 3;                 // the callee and its arguments
    if (n->kid_count != want || v->type_count == 0) {
        fprintf(stderr, "%s:%u:%u: error: %s takes %zu arguments, inside a "
                "generic: %s\n", v->owner->path, at->line, at->col,
                kind == 1 ? "__clc_hash" : kind == 2 ? "__clc_eq" : "__clc_cmp",
                want - 1, kind == 1 ? "(const T *x, uint64_t seed)" :
                kind == 2 ? "(const T *a, const T *b)" : "(const T *a, const T *b, int r)");
        return 0;
    }
    const type_t *t = v->args[0];
    strbuf_t a = {0}, b = {0};
    strbuf_add_str(&a, "*(");
    strbuf_add_str(&a, args[0]);
    strbuf_add_str(&a, ")");
    strbuf_add_str(&b, kind == 1 ? args[1] : "");
    if (kind == 2) {
        strbuf_add_str(&b, "*(");
        strbuf_add_str(&b, args[1]);
        strbuf_add_str(&b, ")");
    }
    if (kind == 3) {                             // b is the second value too
        strbuf_free(&b);
        strbuf_add_str(&b, "*(");
        strbuf_add_str(&b, args[1]);
        strbuf_add_str(&b, ")");
    }
    strbuf_add_str(out, "(");
    if (kind == 1) hash_value(&d, t, a.data, b.data, out);
    else if (kind == 2) eq_values(&d, t, a.data, b.data, out);
    else cmp_values(&d, t, a.data, b.data, args[2], out);
    strbuf_add_str(out, ")");
    strbuf_free(&a);
    strbuf_free(&b);
    return !d.failed;
}
