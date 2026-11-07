#include "module.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"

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

static int is_name(const token_t *t, const char *text) {
    return t->kind == TOK_NAME && tok_is(t, text);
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

// The token closing the bracket at `open` (the parser checked they match).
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

// ------------------------------------------------------------------
// Before parsing
// ------------------------------------------------------------------

void find_imports(const token_list_t *tokens, size_t **out, size_t *count) {
    const token_t *toks = tokens->items;
    size_t cap = *count;
    int depth = 0;

    for (size_t i = 0; toks[i].kind != TOK_EOF; i++) {
        if (is_open(&toks[i])) depth++;
        if (is_close(&toks[i])) depth--;
        if (depth != 0) continue;

        // a top-level item starts here?
        int item_start = i == 0 || is_punct(&toks[i - 1], ";") ||
                         is_punct(&toks[i - 1], "}") ||
                         toks[i - 1].kind == TOK_DIRECTIVE;
        if (item_start && is_name(&toks[i], "import") &&
            toks[i + 1].kind == TOK_NAME && is_punct(&toks[i + 2], ";")) {
            if (*count == cap) *out = grow(*out, &cap, sizeof **out);
            (*out)[(*count)++] = i + 1;
        }
    }
}

// Does module m have a top-level name with the text of token t?
static int module_has(const cl_file_t *m, const token_t *t) {
    for (size_t i = 0; i < m->top_count; i++) {
        if (same_text(&m->tokens.items[m->top[i]], t)) return 1;
    }
    return 0;
}

int merge_module_names(cl_file_t *f, cl_file_t *const *modules,
                       size_t module_count) {
    token_t *toks = f->tokens.items;
    size_t out = 0;

    for (size_t i = 0; i < f->tokens.count; i++) {
        token_t t = toks[i];

        // module . name   written together, not after a . or ->
        if (t.kind == TOK_NAME && i + 2 < f->tokens.count &&
            toks[i + 1].kind == TOK_PUNCT &&
            tok_is(&toks[i + 1], ".") && toks[i + 2].kind == TOK_NAME &&
            toks[i + 1].start == t.start + t.len &&
            toks[i + 2].start == toks[i + 1].start + 1 &&
            !(i > 0 && (is_punct(&toks[i - 1], ".") ||
                        is_punct(&toks[i - 1], "->")))) {
            const cl_file_t *m = NULL;
            for (size_t k = 0; k < module_count; k++) {
                if (tok_is(&t, modules[k]->module)) m = modules[k];
            }
            if (m) {
                const token_t *name = &toks[i + 2];
                if (!module_has(m, name)) {
                    char msg[160];
                    snprintf(msg, sizeof msg, "module %s has no '%.*s'",
                             m->module, (int)name->len, name->start);
                    error_at(f, i + 2, msg);
                    return 0;
                }
                t.len = (size_t)(name->start + name->len - t.start);
                toks[out++] = t;       // one token: "bitset.set"
                i += 2;
                continue;
            }
        }
        toks[out++] = t;
    }
    f->tokens.count = out;
    return 1;
}

// ------------------------------------------------------------------
// After parsing
// ------------------------------------------------------------------

static void add_top(cl_file_t *f, size_t tok, int is_type) {
    if (f->top_count == f->top_cap) {
        size_t cap = f->top_cap;
        f->top = grow(f->top, &cap, sizeof *f->top);
        f->top_is_type = grow(f->top_is_type, &f->top_cap,
                              sizeof *f->top_is_type);
    }
    f->top[f->top_count] = tok;
    f->top_is_type[f->top_count] = is_type;
    f->top_count++;
}

static int decl_is_typedef(const cl_file_t *f, const node_t *decl) {
    for (size_t i = decl->first; i <= decl->last; i++) {
        if (is_name(&f->tokens.items[i], "typedef")) return 1;
    }
    return 0;
}

int read_module_line(cl_file_t *f) {
    node_t *tree = f->tree;
    if (tree->kid_count == 0 || tree->kids[0]->kind != NODE_MODULE) return 1;

    const token_t *name = &f->tokens.items[tree->kids[0]->name];

    // the name must match the file: bitset.cl -> module bitset;
    const char *base = strrchr(f->path, '/');
    base = base ? base + 1 : f->path;
    size_t base_len = strlen(base) - 3;      // without ".cl"
    if (name->len != base_len || memcmp(name->start, base, base_len) != 0) {
        char msg[160];
        snprintf(msg, sizeof msg, "the module name must match the file "
                 "name: %s needs  module %.*s;", base, (int)base_len, base);
        error_at(f, tree->kids[0]->name, msg);
        return 0;
    }

    f->module = malloc(name->len + 1);
    if (!f->module) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    memcpy(f->module, name->start, name->len);
    f->module[name->len] = '\0';

    for (size_t i = 0; i < tree->kid_count; i++) {
        node_t *n = tree->kids[i];
        if (n->kind == NODE_FUNC && n->name != NO_TOKEN) {
            add_top(f, n->name, 0);
        } else if (n->kind == NODE_DECL) {
            int is_type = decl_is_typedef(f, n);
            for (size_t k = 0; k < n->name_count; k++) {
                add_top(f, n->names[k], is_type);
            }
        }
    }
    return 1;
}

void module_type_names(const cl_file_t *m, char ***out, size_t *count) {
    size_t cap = *count;
    for (size_t i = 0; i < m->top_count; i++) {
        if (!m->top_is_type[i]) continue;
        const token_t *t = &m->tokens.items[m->top[i]];
        strbuf_t b = {0};
        strbuf_add_str(&b, m->module);
        strbuf_add_str(&b, ".");
        strbuf_add(&b, t->start, t->len);
        if (*count == cap) *out = grow(*out, &cap, sizeof **out);
        (*out)[(*count)++] = b.data;
    }
}

// ------------------------------------------------------------------
// Renaming
// ------------------------------------------------------------------

typedef struct {
    cl_file_t *f;
    const token_t *toks;
    size_t *scope;        // local names (token indices), innermost last
    size_t scope_count;
    size_t scope_cap;
    int in_function;
} renamer_t;

static char *c_name(const char *module, const char *name, size_t len) {
    strbuf_t b = {0};
    strbuf_add_str(&b, "cl_module_");
    strbuf_add_str(&b, module);
    strbuf_add_str(&b, "_");
    strbuf_add(&b, name, len);
    return b.data;
}

static void add_local(renamer_t *r, size_t tok) {
    if (r->scope_count == r->scope_cap) {
        r->scope = grow(r->scope, &r->scope_cap, sizeof *r->scope);
    }
    r->scope[r->scope_count++] = tok;
}

// Renames token i if it is one of the module's top-level names and no
// local name hides it.
static void rename_tok(renamer_t *r, size_t i) {
    const token_t *t = &r->toks[i];
    if (t->kind != TOK_NAME || r->f->replace[i]) return;
    if (!module_has(r->f, t)) return;
    for (size_t k = r->scope_count; k > 0; k--) {
        if (same_text(&r->toks[r->scope[k - 1]], t)) return;   // hidden
    }
    r->f->replace[i] = c_name(r->f->module, t->start, t->len);
}

static void scan_tokens(renamer_t *r, size_t first, size_t end,
                        const node_t *skip_kids, size_t skip_tok);

// struct { t set; int with : 3; }  — field names are not renamed, types are
static void scan_struct_body(renamer_t *r, size_t open, size_t close) {
    size_t part = open + 1;
    for (size_t i = open + 1; i <= close; i++) {
        if (i < close && is_open(&r->toks[i])) {
            i = match(r->toks, i);
            continue;
        }
        if (i == close || is_punct(&r->toks[i], ";") ||
            is_punct(&r->toks[i], ",")) {
            size_t field = declarator_name(r->toks, part, i);
            scan_tokens(r, part, i, NULL, field);
            part = i + 1;
        }
    }
}

// Renames the names in tokens first .. end-1, skipping the ranges of
// skip_kids' kids (they are visited as nodes) and the token skip_tok.
static void scan_tokens(renamer_t *r, size_t first, size_t end,
                        const node_t *skip_kids, size_t skip_tok) {
    size_t k = 0;
    for (size_t i = first; i < end; i++) {
        const token_t *t = &r->toks[i];

        if (skip_kids) {
            while (k < skip_kids->kid_count && skip_kids->kids[k]->last < i) k++;
            if (k < skip_kids->kid_count && skip_kids->kids[k]->first <= i) {
                i = skip_kids->kids[k]->last;
                continue;
            }
        }
        if (i == skip_tok || t->kind != TOK_NAME) continue;

        // struct tag { ... }   enum tag { ... }
        if (tok_is(t, "struct") || tok_is(t, "union") || tok_is(t, "enum")) {
            size_t j = i + 1;
            if (r->toks[j].kind == TOK_NAME) j++;          // the tag
            if (is_punct(&r->toks[j], "{")) {
                size_t close = match(r->toks, j);
                if (!tok_is(t, "enum")) scan_struct_body(r, j, close);
                i = close;
            } else {
                i = j - 1;
            }
            continue;
        }
        if (i > 0 && (is_punct(&r->toks[i - 1], ".") ||
                      is_punct(&r->toks[i - 1], "->"))) {
            continue;                                     // a.field
        }
        rename_tok(r, i);
    }
}

static void visit(renamer_t *r, const node_t *n) {
    size_t mark = r->scope_count;

    switch (n->kind) {
    case NODE_FUNC: {
        const node_t *body = n->kids[0];
        for (size_t i = 0; i < n->name_count; i++) add_local(r, n->names[i]);
        scan_tokens(r, n->first, body->first, NULL, NO_TOKEN);
        r->in_function++;
        visit(r, body);
        r->in_function--;
        break;
    }
    case NODE_DECL:
        // A local's name hides a module name from here on (in C, already
        // in its own = value).
        if (r->in_function) {
            for (size_t i = 0; i < n->name_count; i++) add_local(r, n->names[i]);
        }
        scan_tokens(r, n->first, n->last + 1, n, NO_TOKEN);
        for (size_t i = 0; i < n->kid_count; i++) visit(r, n->kids[i]);
        return;                      // keep the locals for the rest of the block
    case NODE_NAME:
        rename_tok(r, n->first);
        return;
    case NODE_TYPE:
        scan_tokens(r, n->first, n->last + 1, NULL, NO_TOKEN);
        return;
    case NODE_MEMBER:                // a.x: only a
        visit(r, n->kids[0]);
        return;
    case NODE_LABEL:
    case NODE_IMPORT:
    case NODE_MODULE:
        return;
    default:                         // blocks, for, ...: their own scope
        for (size_t i = 0; i < n->kid_count; i++) visit(r, n->kids[i]);
        break;
    }

    r->scope_count = mark;           // locals end with the block
}

void module_renames(cl_file_t *f) {
    f->replace = calloc(f->tokens.count, sizeof *f->replace);
    if (!f->replace) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }

    // bitset.set  ->  cl_module_bitset_set   (in any file)
    for (size_t i = 0; i < f->tokens.count; i++) {
        const token_t *t = &f->tokens.items[i];
        const char *dot = t->kind == TOK_NAME ? memchr(t->start, '.', t->len) : NULL;
        if (!dot) continue;
        char module[128];
        size_t mlen = (size_t)(dot - t->start);
        if (mlen >= sizeof module) mlen = sizeof module - 1;
        memcpy(module, t->start, mlen);
        module[mlen] = '\0';
        f->replace[i] = c_name(module, dot + 1,
                               (size_t)(t->start + t->len - dot - 1));
    }

    // In a module file: its own top-level names.
    if (f->module) {
        renamer_t r = {f, f->tokens.items, NULL, 0, 0, 0};
        visit(&r, f->tree);
        free(r.scope);
    }
}
