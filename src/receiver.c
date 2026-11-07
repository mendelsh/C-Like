#include "receiver.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"

// ------------------------------------------------------------------
// Small helpers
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

static int is_punct(const token_t *t, const char *text) {
    return t->kind == TOK_PUNCT && tok_is(t, text);
}

static int same_text(const token_t *a, const token_t *b) {
    return a->len == b->len && memcmp(a->start, b->start, a->len) == 0;
}

static int is_open(const token_t *t) {
    return is_punct(t, "(") || is_punct(t, "[") || is_punct(t, "{");
}

static int is_close(const token_t *t) {
    return is_punct(t, ")") || is_punct(t, "]") || is_punct(t, "}");
}

static size_t match(const token_t *toks, size_t open) {
    int depth = 0;
    for (size_t i = open;; i++) {
        if (toks[i].kind == TOK_EOF) return i;
        if (is_open(&toks[i])) depth++;
        if (is_close(&toks[i]) && --depth == 0) return i;
    }
}

static void error_at(const cl_file_t *f, size_t i, const char *msg) {
    const token_t *t = &f->tokens.items[i];
    fprintf(stderr, "%s:%u:%u: error: %s\n", f->path, t->line, t->col, msg);
}

// "cl_module_<module>_<name>"
static int is_c_name(const char *c, const char *module, const token_t *name) {
    size_t mlen = strlen(module);
    return strncmp(c, "cl_module_", 10) == 0 &&
           strncmp(c + 10, module, mlen) == 0 && c[10 + mlen] == '_' &&
           strlen(c + 11 + mlen) == name->len &&
           memcmp(c + 11 + mlen, name->start, name->len) == 0;
}

// ------------------------------------------------------------------
// Types in declarations
// ------------------------------------------------------------------

// Words before the type that don't change it: static const t *p -> t
static int is_qualifier(const token_t *t) {
    static const char *words[] = {
        "const", "volatile", "restrict", "__restrict", "static", "extern",
        "register", "auto", "inline", "__inline", "_Thread_local",
        "thread_local", "constexpr", "_Noreturn", "__extension__",
    };
    for (size_t i = 0; i < sizeof words / sizeof words[0]; i++) {
        if (t->kind == TOK_NAME && tok_is(t, words[i])) return 1;
    }
    return 0;
}

// The type's name token in toks[first .. end-1]: the first name that is
// not a qualifier (attributes skipped). NO_TOKEN if none.
static size_t type_token(const token_t *toks, size_t first, size_t end) {
    for (size_t i = first; i < end; i++) {
        const token_t *t = &toks[i];
        if (t->kind == TOK_NAME &&
            (tok_is(t, "__attribute__") || tok_is(t, "__declspec"))) {
            if (is_punct(&toks[i + 1], "(")) i = match(toks, i + 1);
            continue;
        }
        if (is_qualifier(t)) continue;
        return t->kind == TOK_NAME ? i : NO_TOKEN;
    }
    return NO_TOKEN;
}

// How many * are in toks[first .. end-1], outside brackets.
static int stars(const token_t *toks, size_t first, size_t end) {
    int n = 0;
    for (size_t i = first; i < end; i++) {
        if (is_open(&toks[i])) {
            i = match(toks, i);
            continue;
        }
        if (is_punct(&toks[i], "*")) n++;
    }
    return n;
}

// Is the token a module type? If yes, sets *owner (the module) and
// *type_tok (the typedef's name token in that module).
static int module_type(const cl_file_t *f, size_t tok, const cl_file_t **owner,
                       size_t *type_tok) {
    const char *c = f->replace ? f->replace[tok] : NULL;
    if (!c) return 0;

    for (size_t k = 0; k <= f->imp_count; k++) {
        const cl_file_t *m = k < f->imp_count ? f->imp_modules[k] : f;
        if (!m->module) continue;
        for (size_t i = 0; i < m->top_count; i++) {
            if (!m->top_is_type[i]) continue;
            if (is_c_name(c, m->module, &m->tokens.items[m->top[i]])) {
                *owner = m;
                *type_tok = m->top[i];
                return 1;
            }
        }
    }
    return 0;
}

// ------------------------------------------------------------------
// Module functions (methods)
// ------------------------------------------------------------------

// The part of a function's ( params ) that holds param token `param`:
// sets *first and *end. Returns 0 if not found.
static int param_part(const token_t *toks, const node_t *func, size_t param,
                      size_t *first, size_t *end) {
    size_t open = func->name + 1;
    if (!is_punct(&toks[open], "(")) return 0;
    size_t close = match(toks, open);
    size_t part = open + 1;
    for (size_t i = open + 1; i <= close; i++) {
        if (i < close && is_open(&toks[i])) {
            i = match(toks, i);
            continue;
        }
        if (i == close || is_punct(&toks[i], ",")) {
            if (param >= part && param < i) {
                *first = part;
                *end = i;
                return 1;
            }
            part = i + 1;
        }
    }
    return 0;
}

// The function `name` defined at the top level of module m, or NULL.
static const node_t *find_function(const cl_file_t *m, const token_t *name) {
    for (size_t i = 0; i < m->tree->kid_count; i++) {
        const node_t *n = m->tree->kids[i];
        if (n->kind == NODE_FUNC && n->name != NO_TOKEN &&
            same_text(&m->tokens.items[n->name], name)) {
            return n;
        }
    }
    return NULL;
}

// Does module m's type (typedef name token type_tok) have a struct /
// union field with the text of `field`?
static int type_has_field(const cl_file_t *m, size_t type_tok,
                          const token_t *field) {
    const token_t *toks = m->tokens.items;
    for (size_t i = 0; i < m->tree->kid_count; i++) {
        const node_t *d = m->tree->kids[i];
        if (d->kind != NODE_DECL) continue;
        int declares = 0;
        for (size_t k = 0; k < d->name_count; k++) {
            if (d->names[k] == type_tok) declares = 1;
        }
        if (!declares) continue;

        // typedef struct { ... } t;  -> look at the fields
        for (size_t j = d->first; j < d->last; j++) {
            if (!is_punct(&toks[j], "{")) continue;
            size_t close = match(toks, j);
            size_t part = j + 1;
            for (size_t k = j + 1; k <= close; k++) {
                if (k < close && is_open(&toks[k])) {
                    k = match(toks, k);
                    continue;
                }
                if (k == close || is_punct(&toks[k], ";") ||
                    is_punct(&toks[k], ",")) {
                    size_t name = declarator_name(toks, part, k);
                    if (name != NO_TOKEN && same_text(&toks[name], field)) return 1;
                    part = k + 1;
                }
            }
            return 0;
        }
    }
    return 0;
}

// ------------------------------------------------------------------
// Variables and their types
// ------------------------------------------------------------------

typedef struct {
    size_t tok;              // the variable's name token
    const cl_file_t *owner;  // module of its type, or NULL: not a module type
    size_t type_tok;         // the typedef's name token in owner
    int depth;               // how many * (t *p -> 1)
} var_t;

typedef struct {
    cl_file_t *f;
    const token_t *toks;
    var_t *vars;             // the variables in scope, innermost last
    size_t count;
    size_t cap;
    int failed;
} walker_t;

static void add_var(walker_t *w, var_t v) {
    if (w->count == w->cap) w->vars = grow(w->vars, &w->cap, sizeof *w->vars);
    w->vars[w->count++] = v;
}

// Adds the variable `name` declared in toks[first .. end-1], where the
// part of its declaration (after the last ,) starts at `part`.
static void add_declared(walker_t *w, size_t first, size_t part, size_t name) {
    var_t v = {name, NULL, 0, 0};
    const token_t *after = &w->toks[name + 1];
    // arrays and functions can't be receivers (yet): keep them only to
    // hide outer names
    if (!is_punct(after, "[") && !is_punct(after, "(")) {
        size_t type = type_token(w->toks, first, name);
        if (type != NO_TOKEN && module_type(w->f, type, &v.owner, &v.type_tok)) {
            v.depth = stars(w->toks, part, name);
        }
    }
    add_var(w, v);
}

// The start of the part of declaration d (after a , at depth 0) that
// holds token `name`.
static size_t part_start(const token_t *toks, const node_t *d, size_t name) {
    size_t part = d->first;
    for (size_t i = d->first; i < name; i++) {
        if (is_open(&toks[i])) {
            size_t close = match(toks, i);
            if (close > name) break;          // name is inside ( )
            i = close;
            continue;
        }
        if (is_punct(&toks[i], ",")) part = i + 1;
    }
    return part;
}

static const var_t *find_var(const walker_t *w, const token_t *name) {
    for (size_t i = w->count; i > 0; i--) {
        if (same_text(&w->toks[w->vars[i - 1].tok], name)) return &w->vars[i - 1];
    }
    return NULL;
}

// ------------------------------------------------------------------
// Rewriting x.name(args)
// ------------------------------------------------------------------

static void set_replace(cl_file_t *f, size_t i, char *text) {
    free(f->replace[i]);
    f->replace[i] = text;
}

static char *copy_str(const char *s) {
    strbuf_t b = {0};
    strbuf_add_str(&b, s);
    if (!b.data) strbuf_add(&b, "", 0);
    return b.data;
}

static void error_w(walker_t *w, size_t i, const char *msg) {
    if (!w->failed) error_at(w->f, i, msg);
    w->failed = 1;
}

static void receiver_call(walker_t *w, const node_t *call) {
    const node_t *callee = call->kids[0];
    if (callee->kind != NODE_MEMBER || callee->kids[0]->kind != NODE_NAME) return;

    size_t x = callee->kids[0]->first;          // b
    const token_t *xt = &w->toks[x];
    if (memchr(xt->start, '.', xt->len)) return;   // bitset.x: a module name
    const var_t *v = find_var(w, xt);
    if (!v || !v->owner) return;                // not a module type: plain C

    const cl_file_t *m = v->owner;
    size_t name = callee->name;                 // set
    const token_t *nt = &w->toks[name];
    const token_t *type_name = &m->tokens.items[v->type_tok];
    int arrow = is_punct(&w->toks[callee->op], "->");
    char msg[300];

    const node_t *func = find_function(m, nt);
    int field = type_has_field(m, v->type_tok, nt);
    if (!func) return;                          // a field, or a C error
    if (field) {
        snprintf(msg, sizeof msg, "%.*s.%.*s is both a field of %s.%.*s and "
                 "a function in module %s; rename one", (int)xt->len, xt->start,
                 (int)nt->len, nt->start, m->module, (int)type_name->len,
                 type_name->start, m->module);
        error_w(w, name, msg);
        return;
    }
    if (arrow && v->depth == 0) {
        snprintf(msg, sizeof msg, "%.*s is not a pointer; write %.*s.%.*s",
                 (int)xt->len, xt->start, (int)xt->len, xt->start,
                 (int)nt->len, nt->start);
        error_w(w, callee->op, msg);
        return;
    }

    // The function's first parameter must be the same type.
    if (func->name_count == 0) {
        snprintf(msg, sizeof msg, "%.*s has no parameters, so it can't be "
                 "used as %.*s.%.*s()", (int)nt->len, nt->start,
                 (int)xt->len, xt->start, (int)nt->len, nt->start);
        error_w(w, name, msg);
        return;
    }
    size_t pfirst, pend;
    const token_t *mt = m->tokens.items;
    int ok = func->name_count > 0 &&
             param_part(mt, func, func->names[0], &pfirst, &pend);
    size_t ptype = ok ? type_token(mt, pfirst, func->names[0]) : NO_TOKEN;
    const char *pc = ptype != NO_TOKEN && m->replace ? m->replace[ptype] : NULL;
    if (!pc || !is_c_name(pc, m->module, type_name)) {
        snprintf(msg, sizeof msg, "%.*s's first parameter is not a %s.%.*s, "
                 "so it can't be used as %.*s.%.*s(...)", (int)nt->len,
                 nt->start, m->module, (int)type_name->len, type_name->start,
                 (int)xt->len, xt->start, (int)nt->len, nt->start);
        error_w(w, name, msg);
        return;
    }

    // Pointers: & or * to go from the variable to the parameter.
    int diff = stars(mt, pfirst, func->names[0]) - v->depth;
    if (diff > 1) {
        snprintf(msg, sizeof msg, "%.*s needs %d more * than %.*s has; only "
                 "one & can be added", (int)nt->len, nt->start, diff,
                 (int)xt->len, xt->start);
        error_w(w, name, msg);
        return;
    }

    // b.set(3)  ->  cl_module_bitset_set(&b, 3)
    strbuf_t b = {0};
    strbuf_add_str(&b, "cl_module_");
    strbuf_add_str(&b, m->module);
    strbuf_add_str(&b, "_");
    strbuf_add(&b, nt->start, nt->len);
    strbuf_add_str(&b, "(");
    if (diff == 1) strbuf_add_str(&b, "&");
    for (int i = diff; i < 0; i++) strbuf_add_str(&b, "*");
    if (w->f->replace[x]) strbuf_add_str(&b, w->f->replace[x]);
    else strbuf_add(&b, xt->start, xt->len);
    set_replace(w->f, x, b.data);

    set_replace(w->f, callee->op, copy_str(""));          // .
    set_replace(w->f, name, copy_str(""));                // set
    set_replace(w->f, callee->last + 1,                   // (
                copy_str(call->kid_count > 1 ? ", " : ""));
}

static void visit(walker_t *w, const node_t *n) {
    size_t mark = w->count;

    switch (n->kind) {
    case NODE_FUNC: {
        // the parameters: their types are in the function's ( )
        for (size_t i = 0; i < n->name_count; i++) {
            size_t first, end;
            var_t v = {n->names[i], NULL, 0, 0};
            if (param_part(w->toks, n, n->names[i], &first, &end) &&
                !is_punct(&w->toks[n->names[i] + 1], "[") &&
                !is_punct(&w->toks[n->names[i] + 1], "(")) {
                size_t type = type_token(w->toks, first, n->names[i]);
                if (type != NO_TOKEN &&
                    module_type(w->f, type, &v.owner, &v.type_tok)) {
                    v.depth = stars(w->toks, first, n->names[i]);
                }
            }
            add_var(w, v);
        }
        visit(w, n->kids[0]);
        break;
    }
    case NODE_DECL:
        // in C a name is known right after its declarator, so add first
        for (size_t i = 0; i < n->name_count; i++) {
            size_t name = n->names[i];
            add_declared(w, n->first, part_start(w->toks, n, name), name);
        }
        for (size_t i = 0; i < n->kid_count; i++) visit(w, n->kids[i]);
        return;                  // the names stay for the rest of the block
    case NODE_CALL:
        receiver_call(w, n);
        for (size_t i = 0; i < n->kid_count; i++) visit(w, n->kids[i]);
        return;
    default:
        for (size_t i = 0; i < n->kid_count; i++) visit(w, n->kids[i]);
        break;
    }

    if (n->kind != NODE_FILE) w->count = mark;   // locals end with the block
}

int receiver_calls(cl_file_t *f) {
    walker_t w = {f, f->tokens.items, NULL, 0, 0, 0};
    visit(&w, f->tree);
    free(w.vars);
    return !w.failed;
}
