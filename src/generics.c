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

size_t generic_name_token(const cl_file_t *f, const node_t *def) {
    const node_t *item = def->kids[0];
    if (item->kind == NODE_FUNC) return item->name;
    const token_t *toks = f->tokens.items;
    for (size_t i = item->first; i < item->last; i++) {   // struct record {
        if (toks[i].kind == TOK_NAME &&
            (tok_is(&toks[i], "struct") || tok_is(&toks[i], "union"))) {
            return i + 1;
        }
    }
    return NO_TOKEN;
}

// The generic (function: want_struct 0, struct: 1) named like t, or NULL.
static const node_t *find_generic_kind(const cl_file_t *f, const token_t *t,
                                       int want_struct) {
    for (size_t i = 0; i < f->tree->kid_count; i++) {
        const node_t *g = f->tree->kids[i];
        if (g->kind != NODE_GENERIC_DEF) continue;
        if ((g->kids[0]->kind != NODE_FUNC) != want_struct) continue;
        size_t name = generic_name_token(f, g);
        if (name != NO_TOKEN && same_text(&f->tokens.items[name], t)) return g;
    }
    return NULL;
}

const node_t *find_generic(const cl_file_t *f, const token_t *t) {
    return find_generic_kind(f, t, 0);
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

    char **types = malloc(n->kid_count * sizeof *types);
    if (!types) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    for (size_t i = 0; i < n->kid_count; i++) types[i] = type_c_text(f, n->kids[i]);
    const char *cname = generic_version(f, g, types, w->item);
    for (size_t i = 0; i < n->kid_count; i++) free(types[i]);
    free(types);

    // [int]max  ->  max__int
    set_token(f, n->first, cname);
    for (size_t i = n->first + 1; i <= n->last; i++) set_token(f, i, "");
}

const char *generic_version(cl_file_t *f, const node_t *def,
                            char *const *types, size_t item) {
    // its C name: max__int, pair__int__char_p
    const token_t *name = &f->tokens.items[generic_name_token(f, def)];
    strbuf_t cname = {0};
    strbuf_add(&cname, name->start, name->len);
    for (size_t i = 0; i < def->name_count; i++) {
        strbuf_add_str(&cname, "__");
        add_mangled(&cname, types[i]);
    }
    for (size_t i = 0; i < f->instance_count; i++) {
        if (strcmp(f->instances[i].name, cname.data) == 0) {   // already there
            strbuf_free(&cname);
            return f->instances[i].name;
        }
    }

    instance_t v = {def, NULL, def->name_count, cname.data, item};
    v.types = malloc(def->name_count * sizeof *v.types);
    if (!v.types) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    for (size_t i = 0; i < def->name_count; i++) v.types[i] = copy_str(types[i]);
    add_version(f, v);
    return f->instances[f->instance_count - 1].name;
}

static void visit(walker_t *w, const node_t *n) {
    if (n->kind == NODE_INSTANCE) {
        version_use(w, n);
        return;
    }
    // max(a, b): types.c works out T from the arguments
    if (n->kind == NODE_CALL && n->kids[0]->kind == NODE_NAME &&
        find_generic(w->f, &w->f->tokens.items[n->kids[0]->first])) {
        for (size_t i = 1; i < n->kid_count; i++) visit(w, n->kids[i]);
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

// The token closing the bracket at `open`.
static size_t match_bracket(const token_t *toks, size_t open) {
    int depth = 0;
    for (size_t i = open;; i++) {
        const token_t *t = &toks[i];
        if (t->kind == TOK_EOF) return i;
        if (t->kind != TOK_PUNCT) continue;
        if (tok_is(t, "(") || tok_is(t, "[") || tok_is(t, "{")) depth++;
        if ((tok_is(t, ")") || tok_is(t, "]") || tok_is(t, "}")) && --depth == 0) {
            return i;
        }
    }
}

// [int, char *]record (a generic struct used as a type), at token i:
// adds the version and rewrites the tokens to record__int__char_p.
// Returns the token after it.
static size_t struct_use(walker_t *w, size_t open, size_t close,
                         const node_t *def) {
    cl_file_t *f = w->f;
    const token_t *toks = f->tokens.items;
    size_t name = close + 1;
    char msg[256];

    if (w->in_generic) {
        fail(w, open, "using a generic inside a generic is not supported yet");
        return name + 1;
    }

    // the types between [ and ], split at , (outside brackets)
    char *types[16];
    size_t count = 0, part = open + 1;
    for (size_t i = open + 1; i <= close; i++) {
        const token_t *t = &toks[i];
        if (i < close && t->kind == TOK_PUNCT &&
            (tok_is(t, "(") || tok_is(t, "[") || tok_is(t, "{"))) {
            if (tok_is(t, "[")) {
                fail(w, i, "using a generic inside a generic's [ ] is not "
                     "supported yet");
                goto done;
            }
            i = match_bracket(toks, i);
            continue;
        }
        if (i == close || (t->kind == TOK_PUNCT && tok_is(t, ","))) {
            if (i == part) {
                fail(w, i, "expected a type in [ ]");
                goto done;
            }
            if (count == 16) break;
            node_t type = {0};
            type.first = part;
            type.last = i - 1;
            types[count++] = type_c_text(f, &type);
            part = i + 1;
        }
    }
    if (count != def->name_count) {
        snprintf(msg, sizeof msg, "%.*s takes %zu type%s in [ ], not %zu",
                 (int)toks[name].len, toks[name].start, def->name_count,
                 def->name_count == 1 ? "" : "s", count);
        fail(w, open, msg);
        goto done;
    }

    {
        // [int, char *]record  ->  record__int__char_p  (the name on the
        // last token, so the space after it stays: "... r")
        const char *cname = generic_version(f, def, types, w->item);
        for (size_t i = open; i < name; i++) set_token(f, i, "");
        set_token(f, name, cname);
    }

done:
    for (size_t i = 0; i < count; i++) free(types[i]);
    return name + 1;
}

int generic_versions(cl_file_t *f) {
    walker_t w = {f, 0, 0, 0};
    for (size_t i = 0; i < f->tree->kid_count; i++) {
        const node_t *item = f->tree->kids[i];
        w.item = i;
        w.in_generic = item->kind == NODE_GENERIC_DEF;
        visit(&w, item);
    }

    // Generic structs used as types: [int, char *]record. They can be in
    // any type (declarations, casts, sizeof, parameters), so look at the
    // tokens of each top-level item.
    const token_t *toks = f->tokens.items;
    for (size_t k = 0; k < f->tree->kid_count && !w.failed; k++) {
        const node_t *item = f->tree->kids[k];
        w.item = k;
        w.in_generic = item->kind == NODE_GENERIC_DEF;
        size_t i = item->first;
        if (w.in_generic) i = match_bracket(toks, i) + 1;   // after [K, V]
        while (i <= item->last) {
            if (toks[i].kind == TOK_PUNCT && tok_is(&toks[i], "[")) {
                size_t close = match_bracket(toks, i);
                const node_t *def = toks[close + 1].kind == TOK_NAME
                    ? find_generic_kind(f, &toks[close + 1], 1) : NULL;
                if (def) {
                    i = struct_use(&w, i, close, def);
                    continue;
                }
            }
            i++;
        }
    }
    return !w.failed;
}
