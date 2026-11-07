#include "generics.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"

static int same_text(const token_t *a, const token_t *b) {
    return a->len == b->len && memcmp(a->start, b->start, a->len) == 0;
}

static void error_at(const cl_file_t *f, size_t i, const char *msg) {
    const token_t *t = &f->tokens.items[i];
    fprintf(stderr, "%s:%u:%u: error: %s\n", f->path, t->line, t->col, msg);
}

static char *copy_str(const char *s) {
    strbuf_t b = {0};
    strbuf_add_str(&b, s);
    if (!b.data) strbuf_add(&b, "", 0);
    return b.data;
}

static void set_token(cl_file_t *f, size_t i, const char *text) {
    free(f->replace[i]);
    f->replace[i] = copy_str(text);
}

// The generic function named like token t, or NULL.
static const node_t *find_generic(const cl_file_t *f, const token_t *t) {
    for (size_t i = 0; i < f->tree->kid_count; i++) {
        const node_t *g = f->tree->kids[i];
        if (g->kind != NODE_GENERIC_DEF) continue;
        const node_t *func = g->kids[0];
        if (func->name != NO_TOKEN && same_text(&f->tokens.items[func->name], t)) {
            return g;
        }
    }
    return NULL;
}

// The C text of a type in [ ]: its tokens with one space between them
// (module names in their C form): "unsigned long", "char *".
static char *type_c_text(const cl_file_t *f, const node_t *type) {
    strbuf_t b = {0};
    for (size_t i = type->first; i <= type->last; i++) {
        const token_t *t = &f->tokens.items[i];
        if (b.len) strbuf_add_str(&b, " ");
        if (f->replace && f->replace[i]) strbuf_add_str(&b, f->replace[i]);
        else strbuf_add(&b, t->start, t->len);
    }
    return b.data;
}

// A type as part of a C name: "char *" -> "char_p",
// "unsigned long" -> "unsigned_long".
static void add_mangled(strbuf_t *b, const char *type) {
    for (const char *c = type; *c; c++) {
        if ((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') ||
            (*c >= '0' && *c <= '9') || *c == '_') {
            strbuf_add(b, c, 1);
        } else if (*c == '*') {
            strbuf_add_str(b, "p");
        } else {
            strbuf_add_str(b, "_");
        }
    }
}

static void add_version(cl_file_t *f, instance_t v) {
    if (f->instance_count == f->instance_cap) {
        f->instance_cap = f->instance_cap ? f->instance_cap * 2 : 8;
        instance_t *l = realloc(f->instances, f->instance_cap * sizeof *l);
        if (!l) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        f->instances = l;
    }
    f->instances[f->instance_count++] = v;
}

typedef struct {
    cl_file_t *f;
    size_t item;          // index of the top-level item being walked
    int in_generic;       // inside a generic's body
    int failed;
} walker_t;

static void fail(walker_t *w, size_t tok, const char *msg) {
    if (!w->failed) error_at(w->f, tok, msg);
    w->failed = 1;
}

// [int]max: checks it, adds the version (once), rewrites it to max__int.
static void version_use(walker_t *w, const node_t *n) {
    cl_file_t *f = w->f;
    const token_t *name = &f->tokens.items[n->name];
    char msg[256];

    if (w->in_generic) {
        fail(w, n->first, "using a generic inside a generic is not "
             "supported yet");
        return;
    }
    const node_t *g = find_generic(f, name);
    if (!g) {
        snprintf(msg, sizeof msg, "%.*s is not a generic function "
                 "(one declared with [T] in front)", (int)name->len, name->start);
        fail(w, n->name, msg);
        return;
    }
    if (n->kid_count != g->name_count) {
        snprintf(msg, sizeof msg, "%.*s takes %zu type%s in [ ], not %zu",
                 (int)name->len, name->start, g->name_count,
                 g->name_count == 1 ? "" : "s", n->kid_count);
        fail(w, n->first, msg);
        return;
    }

    // its C name: max__int, pair__int__char_p
    instance_t v = {g, NULL, n->kid_count, NULL, w->item};
    v.types = malloc(n->kid_count * sizeof *v.types);
    if (!v.types) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    strbuf_t cname = {0};
    strbuf_add(&cname, name->start, name->len);
    for (size_t i = 0; i < n->kid_count; i++) {
        v.types[i] = type_c_text(f, n->kids[i]);
        strbuf_add_str(&cname, "__");
        add_mangled(&cname, v.types[i]);
    }
    v.name = cname.data;

    // [int]max  ->  max__int
    set_token(f, n->first, v.name);
    for (size_t i = n->first + 1; i <= n->last; i++) set_token(f, i, "");

    for (size_t i = 0; i < f->instance_count; i++) {
        if (strcmp(f->instances[i].name, v.name) == 0) {    // already there
            for (size_t k = 0; k < v.type_count; k++) free(v.types[k]);
            free(v.types);
            free(v.name);
            return;
        }
    }
    add_version(f, v);
}

static void visit(walker_t *w, const node_t *n) {
    if (n->kind == NODE_INSTANCE) {
        version_use(w, n);
        return;
    }
    if (n->kind == NODE_NAME) {
        const token_t *t = &w->f->tokens.items[n->first];
        if (find_generic(w->f, t)) {
            char msg[256];
            snprintf(msg, sizeof msg, "%.*s is generic: write which version, "
                     "like [int]%.*s(...)", (int)t->len, t->start,
                     (int)t->len, t->start);
            fail(w, n->first, msg);
        }
        return;
    }
    for (size_t i = 0; i < n->kid_count; i++) visit(w, n->kids[i]);
}

int generic_versions(cl_file_t *f) {
    walker_t w = {f, 0, 0, 0};
    for (size_t i = 0; i < f->tree->kid_count; i++) {
        const node_t *item = f->tree->kids[i];
        w.item = i;
        w.in_generic = item->kind == NODE_GENERIC_DEF;
        visit(&w, item);
    }
    return !w.failed;
}
