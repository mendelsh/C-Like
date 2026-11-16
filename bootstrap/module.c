#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>

#line 1 "src/module.c-l"
#include "module.h"
#line 3 "src/module.c-l"
#include <stdio.h>
#line 4 "src/module.c-l"
#include <stdlib.h>
#line 5 "src/module.c-l"
#include <string.h>
#line 7 "src/module.c-l"
#include "parser.h"

#line 655 "src/module.c-l"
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
    int failed;           // an error was printed
} renamer_t;
#line 9 "src/module.c-l"
static void *grow(void *items, size_t *cap, size_t item_size);
#line 19 "src/module.c-l"
static int is_punct(const token_t *t, const char *text);
#line 23 "src/module.c-l"
static int is_name(const token_t *t, const char *text);
#line 27 "src/module.c-l"
static int same_text(const token_t *a, const token_t *b);
#line 31 "src/module.c-l"
static int is_open(const token_t *t);
#line 35 "src/module.c-l"
static int is_close(const token_t *t);
#line 40 "src/module.c-l"
static size_t match(const token_t *toks, size_t open);
#line 49 "src/module.c-l"
static void error_at(const cl_file_t *f, size_t i, const char *msg);
#line 61 "src/module.c-l"
static size_t path_end(const token_t *toks, size_t j);
#line 70 "src/module.c-l"
void find_imports(const token_list_t *tokens, import_line_t **out,
                  size_t *count);
#line 136 "src/module.c-l"
static int module_has(const cl_file_t *m, const token_t *t);
#line 150 "src/module.c-l"
static int module_has_public(const cl_file_t *m, const token_t *t);
#line 165 "src/module.c-l"
int module_is_private(const cl_file_t *m, const token_t *t);
#line 169 "src/module.c-l"
static char *token_string(const token_t *t);
#line 181 "src/module.c-l"
static const token_t *shared_name(const cl_file_t *a, const cl_file_t *b);
#line 192 "src/module.c-l"
int add_import(cl_file_t *f, cl_file_t *m, import_line_t line);
#line 245 "src/module.c-l"
static const cl_file_t *module_for_prefix(const cl_file_t *f,
                                          const char *start, size_t len);
#line 256 "src/module.c-l"
int merge_module_names(cl_file_t *f);
#line 360 "src/module.c-l"
void import_type_names(const cl_file_t *f, char ***out, size_t *count);
#line 385 "src/module.c-l"
static void add_top(cl_file_t *f, size_t tok, int is_type, int is_private);
#line 402 "src/module.c-l"
static int item_is_private(const cl_file_t *f, const node_t *n);
#line 417 "src/module.c-l"
static int decl_is_typedef(const cl_file_t *f, const node_t *decl);
#line 427 "src/module.c-l"
static void add_tags(cl_file_t *f, const node_t *d, int is_private);
#line 468 "src/module.c-l"
static int is_word_char(char c);
#line 475 "src/module.c-l"
static int directive_word(const token_t *t, const char *word, const char **rest);
#line 491 "src/module.c-l"
static void read_macros(cl_file_t *f);
#line 540 "src/module.c-l"
int read_module_line(cl_file_t *f);
#line 621 "src/module.c-l"
int check_open_imports(const cl_file_t *f);
#line 669 "src/module.c-l"
static char *c_name(const char *module, const char *name, size_t len);
#line 678 "src/module.c-l"
static void add_local(renamer_t *r, size_t tok);
#line 685 "src/module.c-l"
static void rename_any(renamer_t *r, size_t i, int scoped);
#line 689 "src/module.c-l"
static void rename_tok(renamer_t *r, size_t i);
#line 695 "src/module.c-l"
static void rename_tag(renamer_t *r, size_t i);
#line 704 "src/module.c-l"
static int macro_meets_local(renamer_t *r, size_t i);
#line 769 "src/module.c-l"
static int top_declares(const cl_file_t *g, const token_t *t);
#line 797 "src/module.c-l"
static int open_private(renamer_t *r, size_t i);
#line 815 "src/module.c-l"
static void rename_any(renamer_t *r, size_t i, int scoped);
#line 848 "src/module.c-l"
static void scan_tokens(renamer_t *r, size_t first, size_t end,
                        const node_t *skip_kids, size_t skip_tok);
#line 852 "src/module.c-l"
static void scan_struct_body(renamer_t *r, size_t open, size_t close);
#line 870 "src/module.c-l"
static void scan_tokens(renamer_t *r, size_t first, size_t end,
                        const node_t *skip_kids, size_t skip_tok);
#line 911 "src/module.c-l"
static void visit(renamer_t *r, const node_t *n);
#line 968 "src/module.c-l"
static char *directive_c_name(const cl_file_t *f, const char *s, size_t n);
#line 985 "src/module.c-l"
static void rename_directive(cl_file_t *f, size_t i);
#line 1073 "src/module.c-l"
int module_renames(cl_file_t *f);
#line 9 "src/module.c-l"
static void *grow(void *items, size_t *cap, size_t item_size) {
    *cap = *cap ? *cap * 2 : 8;
    void *p = realloc(items, *cap * item_size);
    if (!p) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    return p;
}
#line 19 "src/module.c-l"
static int is_punct(const token_t *t, const char *text) {
    return t->kind == TOK_PUNCT && tok_is(t, text);
}
#line 23 "src/module.c-l"
static int is_name(const token_t *t, const char *text) {
    return t->kind == TOK_NAME && tok_is(t, text);
}
#line 27 "src/module.c-l"
static int same_text(const token_t *a, const token_t *b) {
    return a->len == b->len && memcmp(a->start, b->start, a->len) == 0;
}
#line 31 "src/module.c-l"
static int is_open(const token_t *t) {
    return is_punct(t, "(") || is_punct(t, "[") || is_punct(t, "{");
}
#line 35 "src/module.c-l"
static int is_close(const token_t *t) {
    return is_punct(t, ")") || is_punct(t, "]") || is_punct(t, "}");
}
#line 39 "src/module.c-l"
// The token closing the bracket at `open` (the parser checked they match).
static size_t match(const token_t *toks, size_t open) {
    int depth = 0;
    for (size_t i = open;; i++) {
        if (toks[i].kind == TOK_EOF) return i;
        if (is_open(&toks[i])) depth++;
        if (is_close(&toks[i]) && --depth == 0) return i;
    }
}
#line 49 "src/module.c-l"
static void error_at(const cl_file_t *f, size_t i, const char *msg) {
    const token_t *t = &f->tokens.items[i];
    fprintf(stderr, "%s:%u:%u: error: %s\n", f->path, t->line, t->col, msg);
    macro_note(f->path, t);
}
#line 55 "src/module.c-l"
// ------------------------------------------------------------------
// Before parsing
// ------------------------------------------------------------------

// A module path at token j: name, or name/name/... on one line. Its last
// name's token, or NO_TOKEN if there is none.
static size_t path_end(const token_t *toks, size_t j) {
    if (toks[j].kind != TOK_NAME) return NO_TOKEN;
    while (is_punct(&toks[j + 1], "/") && toks[j + 1].line == toks[j].line &&
           toks[j + 2].kind == TOK_NAME && toks[j + 2].line == toks[j].line) {
        j += 2;
    }
    return j;
}
#line 70 "src/module.c-l"
void find_imports(const token_list_t *tokens, import_line_t **out,
                  size_t *count) {
    const token_t *toks = tokens->items;
    size_t cap = *count;
    int depth = 0;

    for (size_t i = 0; toks[i].kind != TOK_EOF; i++) {
        if (is_open(&toks[i])) depth++;
        if (is_close(&toks[i])) depth--;
        if (depth != 0) continue;

        // #import ( name ... ): one per line, then ). A group that isn't
        // like that is left to the parser (it says what's wrong).
        if (tok_is_hash(&toks[i], "import") && is_punct(&toks[i + 1], "(")) {
            for (int pass = 0; pass < 2; pass++) {
                size_t j = i + 2;
                unsigned prev = toks[i + 1].line;
                int ok = 1;
                while (ok && !is_punct(&toks[j], ")")) {
                    size_t e = path_end(toks, j);
                    if (e == NO_TOKEN || (j > i + 2 && toks[j].line == prev)) {
                        ok = 0;
                        break;
                    }
                    import_line_t line = {e, NO_TOKEN, j};
                    size_t last = e;
                    if (is_name(&toks[e + 1], "as") && toks[e + 1].line == toks[e].line &&
                        toks[e + 2].kind == TOK_NAME && toks[e + 2].line == toks[e].line) {
                        line.alias = e + 2;
                        last = e + 2;
                    }
                    if (pass == 1) {
                        if (*count == cap) *out = grow(*out, &cap, sizeof **out);
                        (*out)[(*count)++] = line;
                    }
                    prev = toks[j].line;
                    j = last + 1;
                }
                if (!ok) break;              // the parser will report it
            }
            continue;
        }
        // #import name   (the lexer made "#import" one token)
        if (!tok_is_hash(&toks[i], "import") || toks[i + 1].kind != TOK_NAME) {
            continue;
        }
        unsigned ln = toks[i].line;
        size_t e = path_end(toks, i + 1);            // #import net/http
        import_line_t line = {e, NO_TOKEN, i + 1};
        size_t last = e;
        if (is_name(&toks[e + 1], "as") && toks[e + 1].line == ln &&
            toks[e + 2].kind == TOK_NAME && toks[e + 2].line == ln) {
            line.alias = e + 2;          // #import name as alias
            last = e + 2;
        }
        if (toks[last + 1].kind != TOK_EOF && toks[last + 1].line == ln) {
            continue;                    // more on the line: the parser says
        }
        if (*count == cap) *out = grow(*out, &cap, sizeof **out);
        (*out)[(*count)++] = line;
    }
}
#line 133 "src/module.c-l"
// Does module m have a top-level name with the text of token t?
// (A folder module: in any of its files.)
// (A folder module: in any of its files. Its macros count too.)
static int module_has(const cl_file_t *m, const token_t *t) {
    for (size_t p = 0; p < part_count(m); p++) {
        const cl_file_t *g = part_of(m, p);
        for (size_t i = 0; i < g->top_count; i++) {
            if (same_text(&g->tokens.items[g->top[i]], t)) return 1;
        }
        for (size_t i = 0; i < g->macro_count; i++) {
            if (same_text(&g->macros[i], t)) return 1;
        }
    }
    return 0;
}
#line 149 "src/module.c-l"
// Same, but only names other files may use (not static ones).
static int module_has_public(const cl_file_t *m, const token_t *t) {
    for (size_t p = 0; p < part_count(m); p++) {
        const cl_file_t *g = part_of(m, p);
        for (size_t i = 0; i < g->top_count; i++) {
            if (!g->top_is_private[i] && same_text(&g->tokens.items[g->top[i]], t)) {
                return 1;
            }
        }
        for (size_t i = 0; i < g->macro_count; i++) {
            if (!g->macro_private[i] && same_text(&g->macros[i], t)) return 1;
        }
    }
    return 0;
}
#line 165 "src/module.c-l"
int module_is_private(const cl_file_t *m, const token_t *t) {
    return module_has(m, t) && !module_has_public(m, t);
}
#line 169 "src/module.c-l"
static char *token_string(const token_t *t) {
    char *c = malloc(t->len + 1);
    if (!c) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    memcpy(c, t->start, t->len);
    c[t->len] = '\0';
    return c;
}
#line 180 "src/module.c-l"
// A top-level name in both a and b, or NULL.
static const token_t *shared_name(const cl_file_t *a, const cl_file_t *b) {
    for (size_t p = 0; p < part_count(a); p++) {
        const cl_file_t *g = part_of(a, p);
        for (size_t i = 0; i < g->top_count; i++) {
            const token_t *t = &g->tokens.items[g->top[i]];
            if (!g->top_is_private[i] && module_has_public(b, t)) return t;
        }
    }
    return NULL;
}
#line 192 "src/module.c-l"
int add_import(cl_file_t *f, cl_file_t *m, import_line_t line) {
    const token_t *alias = line.alias != NO_TOKEN
                           ? &f->tokens.items[line.alias] : NULL;
    size_t where = line.alias != NO_TOKEN ? line.alias : line.name;
    char msg[256];

    if (!m->module) {
        if (alias) {
            snprintf(msg, sizeof msg, "%s is not a module (it has no "
                     "#module line), so it can't be imported with 'as'",
                     m->path);
            error_at(f, line.alias, msg);
            return 0;
        }
        return 1;            // a plain C file: its names are just global
    }

    char *prefix = NULL;     // NULL: import ... as _
    if (!alias) prefix = token_string(&f->tokens.items[line.name]);
    else if (!tok_is(alias, "_")) prefix = token_string(alias);

    for (size_t i = 0; i < f->imp_count; i++) {
        if (prefix && f->imp_prefixes[i] && strcmp(prefix, f->imp_prefixes[i]) == 0) {
            snprintf(msg, sizeof msg, "'%s' is already used for another "
                     "import in this file", prefix);
            error_at(f, where, msg);
            free(prefix);
            return 0;
        }
        const token_t *both;
        if (!prefix && !f->imp_prefixes[i] &&
            (both = shared_name(m, f->imp_modules[i])) != NULL) {
            snprintf(msg, sizeof msg, "modules %s and %s both have '%.*s'; "
                     "import one of them with a name", f->imp_modules[i]->module,
                     m->module, (int)both->len, both->start);
            error_at(f, where, msg);
            return 0;
        }
    }

    if (f->imp_count == f->imp_cap) {
        size_t cap = f->imp_cap;
        f->imp_modules = grow(f->imp_modules, &cap, sizeof *f->imp_modules);
        f->imp_prefixes = grow(f->imp_prefixes, &f->imp_cap,
                               sizeof *f->imp_prefixes);
    }
    f->imp_modules[f->imp_count] = m;
    f->imp_prefixes[f->imp_count] = prefix;
    f->imp_count++;
    return 1;
}
#line 244 "src/module.c-l"
// The module imported with prefix t ("bs" in bs.set), or NULL.
static const cl_file_t *module_for_prefix(const cl_file_t *f,
                                          const char *start, size_t len) {
    for (size_t i = 0; i < f->imp_count; i++) {
        const char *p = f->imp_prefixes[i];
        if (p && strlen(p) == len && memcmp(p, start, len) == 0) {
            return f->imp_modules[i];
        }
    }
    return NULL;
}
#line 256 "src/module.c-l"
int merge_module_names(cl_file_t *f) {
    token_t *toks = f->tokens.items;
    size_t out = 0;
    free(f->c_global);
    f->c_global = NULL;
    if (f->c_prefix) {
        f->c_global = calloc(f->tokens.count + 1, 1);
        if (!f->c_global) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
    }

    for (size_t i = 0; i < f->tokens.count; i++) {
        token_t t = toks[i];

        // c.free merged already (a second time here, after macros are
        // expanded): still C's
        if (f->c_prefix && t.kind == TOK_NAME) {
            const char *dot = memchr(t.start, '.', t.len);
            size_t plen = strlen(f->c_prefix);
            if (dot && (size_t)(dot - t.start) == plen &&
                memcmp(t.start, f->c_prefix, plen) == 0) {
                f->c_global[out] = 1;
                toks[out++] = t;
                continue;
            }
        }

        // c.free (#import c): C's own free, one token "free"
        if (f->c_prefix && t.kind == TOK_NAME && tok_is(&t, f->c_prefix) &&
            i + 2 < f->tokens.count && toks[i + 1].kind == TOK_PUNCT &&
            tok_is(&toks[i + 1], ".") && toks[i + 2].kind == TOK_NAME &&
            toks[i + 1].start == t.start + t.len &&
            toks[i + 2].start == toks[i + 1].start + 1 &&
            !(i > 0 && (is_punct(&toks[i - 1], ".") || is_punct(&toks[i - 1], "->")))) {
            f->c_global[out] = 1;
            t.len = (size_t)(toks[i + 2].start + toks[i + 2].len - t.start);
            toks[out++] = t;                   // one token "c.free"
            i += 2;
            continue;
        }

        // prefix . name   written together, not after a . or ->
        if (t.kind == TOK_NAME && i + 2 < f->tokens.count &&
            toks[i + 1].kind == TOK_PUNCT &&
            tok_is(&toks[i + 1], ".") && toks[i + 2].kind == TOK_NAME &&
            toks[i + 1].start == t.start + t.len &&
            toks[i + 2].start == toks[i + 1].start + 1 &&
            !(i > 0 && (is_punct(&toks[i - 1], ".") ||
                        is_punct(&toks[i - 1], "->")))) {
            const cl_file_t *m = module_for_prefix(f, t.start, t.len);
            if (m) {
                const token_t *name = &toks[i + 2];
                if (!module_has(m, name)) {
                    char msg[160];
                    snprintf(msg, sizeof msg, "module %s has no '%.*s'",
                             m->module, (int)name->len, name->start);
                    error_at(f, i + 2, msg);
                    return 0;
                }
                if (!module_has_public(m, name)) {
                    char msg[200];
                    snprintf(msg, sizeof msg, "'%.*s' is private to module %s "
                             "(it's static)", (int)name->len, name->start,
                             m->module);
                    error_at(f, i + 2, msg);
                    return 0;
                }
                t.len = (size_t)(name->start + name->len - t.start);
                toks[out++] = t;       // one token: "bs.set"
                i += 2;
                continue;
            }
            // bitset.set after  #import bitset as bs  -> say so
            for (size_t k = 0; k < f->imp_count; k++) {
                const cl_file_t *im = f->imp_modules[k];
                // (only if the module has that name: a local struct
                // variable may be called like the module, a.x is fine)
                if (!tok_is(&t, im->module) || module_for_prefix(f, t.start, t.len) ||
                    !module_has(im, &toks[i + 2])) {
                    continue;
                }
                char msg[200];
                if (f->imp_prefixes[k]) {
                    snprintf(msg, sizeof msg, "module %s is imported as %s "
                             "here; write %s.%.*s", im->module,
                             f->imp_prefixes[k], f->imp_prefixes[k],
                             (int)toks[i + 2].len, toks[i + 2].start);
                } else {
                    snprintf(msg, sizeof msg, "module %s is imported as _ "
                             "here; write just %.*s", im->module,
                             (int)toks[i + 2].len, toks[i + 2].start);
                }
                error_at(f, i, msg);
                return 0;
            }
        }
        toks[out++] = t;
    }
    f->tokens.count = out;
    return 1;
}
#line 360 "src/module.c-l"
void import_type_names(const cl_file_t *f, char ***out, size_t *count) {
    size_t cap = *count;
    for (size_t k = 0; k < f->imp_count; k++) {
        for (size_t p = 0; p < part_count(f->imp_modules[k]); p++) {
            const cl_file_t *m = part_of(f->imp_modules[k], p);
            for (size_t i = 0; i < m->top_count; i++) {
                if (!m->top_is_type[i] || m->top_is_private[i]) continue;
                const token_t *t = &m->tokens.items[m->top[i]];
                strbuf_t b = {0};
                if (f->imp_prefixes[k]) {
                    strbuf_add_str(&b, f->imp_prefixes[k]);
                    strbuf_add_str(&b, ".");
                }
                strbuf_add(&b, t->start, t->len);
                if (*count == cap) *out = grow(*out, &cap, sizeof **out);
                (*out)[(*count)++] = b.data;
            }
        }
    }
}
#line 381 "src/module.c-l"
// ------------------------------------------------------------------
// After parsing
// ------------------------------------------------------------------

static void add_top(cl_file_t *f, size_t tok, int is_type, int is_private) {
    if (f->top_count == f->top_cap) {
        size_t cap = f->top_cap;
        f->top = grow(f->top, &cap, sizeof *f->top);
        cap = f->top_cap;
        f->top_is_type = grow(f->top_is_type, &cap, sizeof *f->top_is_type);
        f->top_is_private = grow(f->top_is_private, &f->top_cap,
                                 sizeof *f->top_is_private);
    }
    f->top[f->top_count] = tok;
    f->top_is_type[f->top_count] = is_type;
    f->top_is_private[f->top_count] = is_private;
    f->top_count++;
}
#line 400 "src/module.c-l"
// Is item n private: inside static { }, or written with static
// (static int count;  static void helper(void) { ... })?
static int item_is_private(const cl_file_t *f, const node_t *n) {
    if (n->static_block) return 1;
    if (n->kind == NODE_GENERIC_DEF) n = n->kids[0];
    const token_t *toks = f->tokens.items;
    size_t end = n->kind == NODE_FUNC && n->name != NO_TOKEN ? n->name : n->last;
    for (size_t i = n->first; i < end; i++) {
        if (is_open(&toks[i])) {                 // not inside ( ) [ ] { }
            i = match(toks, i);
            continue;
        }
        if (is_name(&toks[i], "static")) return 1;
    }
    return 0;
}
#line 417 "src/module.c-l"
static int decl_is_typedef(const cl_file_t *f, const node_t *decl) {
    for (size_t i = decl->first; i <= decl->last; i++) {
        if (is_name(&f->tokens.items[i], "typedef")) return 1;
    }
    return 0;
}
#line 424 "src/module.c-l"
// struct / union / enum names declared by top-level declaration d (they
// are types: struct pair { ... } is usable as pair), and the constants
// of its enums (enum color { RED, GREEN } -> RED, GREEN).
static void add_tags(cl_file_t *f, const node_t *d, int is_private) {
    const token_t *toks = f->tokens.items;
    for (size_t i = d->first; i < d->last; i++) {
        // not inside ( ) [ ]; but inside { }: a struct defined in a
        // struct (struct outer { struct inner { ... } in; }) is a
        // file-level name in C too
        if (is_open(&toks[i]) && !is_punct(&toks[i], "{")) {
            i = match(toks, i);
            continue;
        }
        int is_enum = is_name(&toks[i], "enum");
        if (!is_enum && !is_name(&toks[i], "struct") && !is_name(&toks[i], "union")) {
            continue;
        }
        size_t j = i + 1;
        if (toks[j].kind == TOK_NAME) {
            // struct pair { ... }   or   struct pair;  (alone)
            if (is_punct(&toks[j + 1], "{") ||
                (i == d->first && j + 1 == d->last && is_punct(&toks[j + 1], ";"))) {
                add_top(f, j, 1, is_private);
            }
            j++;
        }
        if (is_enum && is_punct(&toks[j], "{")) {
            size_t close = match(toks, j);
            size_t part = j + 1;
            for (size_t k = j + 1; k <= close; k++) {
                if (k < close && is_open(&toks[k])) {
                    k = match(toks, k);
                    continue;
                }
                if (k == close || is_punct(&toks[k], ",")) {
                    size_t name = declarator_name(toks, part, k);
                    if (name != NO_TOKEN) add_top(f, name, 0, is_private);
                    part = k + 1;
                }
            }
        }
    }
}
#line 468 "src/module.c-l"
static int is_word_char(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_';
}
#line 473 "src/module.c-l"
// # line t's directive word and what follows: "#  define MAX 8" -> the
// word "define"; *rest: after it (spaces skipped).
static int directive_word(const token_t *t, const char *word, const char **rest) {
    const char *c = t->start + 1, *end = t->start + t->len;
    while (c < end && (*c == ' ' || *c == '\t')) c++;
    size_t n = strlen(word);
    if ((size_t)(end - c) < n || memcmp(c, word, n) != 0 ||
        (c + n < end && is_word_char(c[n]))) {
        return 0;
    }
    c += n;
    while (c < end && (*c == ' ' || *c == '\t')) c++;
    *rest = c;
    return 1;
}
#line 489 "src/module.c-l"
// A module's #define names: f->macros, private inside static { } or
// after the word static (static #macro ...).
static void read_macros(cl_file_t *f) {
    const token_t *toks = f->tokens.items;
    size_t block_start = NO_TOKEN;      // the open static { }, if any
    int next_private = 0;               // static right before this #define
    size_t k = 0;                       // the next top-level item
    for (size_t i = 0; i < f->tokens.count; i++) {
        while (k < f->tree->kid_count && f->tree->kids[k]->first <= i) {
            const node_t *n = f->tree->kids[k++];
            if (n->kind != NODE_STATIC_MARK) continue;
            if (n->first == n->last) {               // static #macro
                next_private = 1;
                continue;
            }
            block_start = is_name(&toks[n->first], "static") ? n->first : NO_TOKEN;
        }
        const char *name;
        if (toks[i].kind != TOK_DIRECTIVE || !directive_word(&toks[i], "define", &name)) {
            continue;
        }
        const char *end = toks[i].start + toks[i].len;
        size_t len = 0;
        while (name + len < end && is_word_char(name[len])) len++;
        if (len == 0) continue;
        // _GNU_SOURCE, __STDC_WANT_LIB_EXT1__: the system's names (C
        // reserves them), not the module's
        if (name[0] == '_' && len > 1 && (name[1] == '_' ||
                                          (name[1] >= 'A' && name[1] <= 'Z'))) {
            continue;
        }
        if (f->macro_count == f->macro_cap) {
            size_t cap = f->macro_cap;
            f->macros = grow(f->macros, &cap, sizeof *f->macros);
            cap = f->macro_cap;
            f->macro_line = grow(f->macro_line, &cap, sizeof *f->macro_line);
            f->macro_private = grow(f->macro_private, &f->macro_cap,
                                    sizeof *f->macro_private);
        }
        f->macro_line[f->macro_count] = i;
        token_t t = toks[i];
        t.kind = TOK_NAME;
        t.start = name;
        t.len = len;
        f->macros[f->macro_count] = t;
        f->macro_private[f->macro_count] = block_start != NO_TOKEN || next_private;
        next_private = 0;
        f->macro_count++;
    }
}
#line 540 "src/module.c-l"
int read_module_line(cl_file_t *f) {
    node_t *tree = f->tree;
    if (tree->kid_count == 0 || tree->kids[0]->kind != NODE_MODULE) {
        read_macros(f);             // (only for check_open_imports)
        return 1;
    }

    const token_t *name = &f->tokens.items[tree->kids[0]->name];

    // the name must match the file: bitset.c-l -> #module bitset
    // (in a folder module, the folder: bitset/ops.c-l -> #module bitset)
    const char *end = f->path + strlen(f->path) - CL_EXT_LEN;   // no ".c-l"
    if (f->part_count) {
        end = strrchr(f->path, '/');                    // the folder
        if (!end) end = f->path;
    }
    const char *base = end;
    while (base > f->path && base[-1] != '/') base--;
    size_t base_len = (size_t)(end - base);
    const char *shown = strrchr(f->path, '/');       // wrongname.c-l,
    shown = shown ? shown + 1 : f->path;             // or bitset/ops.c-l
    if (f->part_count) shown = base;
    if (name->len != base_len || memcmp(name->start, base, base_len) != 0) {
        char msg[300];
        snprintf(msg, sizeof msg, "the module name must match the %s "
                 "name: %s needs  #module %.*s",
                 f->part_count ? "folder" : "file", shown, (int)base_len, base);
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
    if (!f->c_module) {                 // (the loader may set the path)
        f->c_module = malloc(name->len + 1);
        if (!f->c_module) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        memcpy(f->c_module, f->module, name->len + 1);
    }
    read_macros(f);

    for (size_t i = 0; i < tree->kid_count; i++) {
        node_t *n = tree->kids[i];
        int priv = item_is_private(f, n);
        if (n->kind == NODE_FUNC && n->name != NO_TOKEN) {
            add_top(f, n->name, 0, priv);
        } else if (n->kind == NODE_GENERIC_DEF) {
            // [T] void push(...): push;  [T] struct t { ... }: t (a type)
            const node_t *item = n->kids[0];
            if (item->kind == NODE_FUNC && item->name != NO_TOKEN) {
                add_top(f, item->name, 0, priv);
            } else if (item->kind == NODE_DECL && decl_is_typedef(f, item) &&
                       item->name_count == 1) {      // [T] typedef T List[..];
                add_top(f, item->names[0], 1, priv);
            } else {
                for (size_t j = item->first; j < item->last; j++) {
                    if (is_name(&f->tokens.items[j], "struct") ||
                        is_name(&f->tokens.items[j], "union")) {
                        add_top(f, j + 1, 1, priv);
                        break;
                    }
                }
            }
        } else if (n->kind == NODE_DECL) {
            int is_type = decl_is_typedef(f, n);
            for (size_t k = 0; k < n->name_count; k++) {
                add_top(f, n->names[k], is_type, priv);
            }
            add_tags(f, n, priv);
        }
    }
    return 1;
}
#line 621 "src/module.c-l"
int check_open_imports(const cl_file_t *f) {
    for (size_t i = 0; i < f->tree->kid_count; i++) {
        const node_t *n = f->tree->kids[i];
        size_t one = n->kind == NODE_FUNC ? n->name : NO_TOKEN;
        size_t count = n->kind == NODE_DECL ? n->name_count : (one != NO_TOKEN);
        for (size_t k = 0; k < count; k++) {
            size_t tok = n->kind == NODE_DECL ? n->names[k] : one;
            const token_t *t = &f->tokens.items[tok];
            for (size_t m = 0; m < f->imp_count; m++) {
                if (f->imp_prefixes[m] || !module_has_public(f->imp_modules[m], t)) continue;
                char msg[200];
                snprintf(msg, sizeof msg, "'%.*s' is also in module %s "
                         "(imported as _); rename one, or import it with a "
                         "name", (int)t->len, t->start,
                         f->imp_modules[m]->module);
                error_at(f, tok, msg);
                return 0;
            }
        }
    }
    for (size_t i = 0; i < f->macro_count; i++) {        // #define names
        const token_t *t = &f->macros[i];
        for (size_t m = 0; m < f->imp_count; m++) {
            if (f->imp_prefixes[m] || !module_has_public(f->imp_modules[m], t)) continue;
            fprintf(stderr, "%s:%u:%u: error: '%.*s' is also in module %s "
                    "(imported as _); rename one, or import it with a name\n",
                    f->path, t->line, t->col, (int)t->len, t->start,
                    f->imp_modules[m]->module);
            return 0;
        }
    }
    return 1;
}
#line 669 "src/module.c-l"
static char *c_name(const char *module, const char *name, size_t len) {
    strbuf_t b = {0};
    strbuf_add_str(&b, "cl_module_");
    strbuf_add_str(&b, module);
    strbuf_add_str(&b, "_");
    strbuf_add(&b, name, len);
    return b.data;
}
#line 678 "src/module.c-l"
static void add_local(renamer_t *r, size_t tok) {
    if (r->scope_count == r->scope_cap) {
        r->scope = grow(r->scope, &r->scope_cap, sizeof *r->scope);
    }
    r->scope[r->scope_count++] = tok;
}
#line 687 "src/module.c-l"
// Renames token i if it is a top-level name of this module, or of a
// module imported "as _", and no local name hides it.
static void rename_tok(renamer_t *r, size_t i) {
    rename_any(r, i, 1);
}
#line 693 "src/module.c-l"
// Same, for a struct / union / enum name after the word struct: local
// variables don't hide those (in C they are separate names).
static void rename_tag(renamer_t *r, size_t i) {
    rename_any(r, i, 0);
}
#line 699 "src/module.c-l"
// Macro m of this module (token t) used where locals are in scope: does
// its body use a module name that a local hides here? In C a macro's
// names mean what they mean where it is used (here: the local), but clc
// wrote the module's (#define TOTAL (count + 1) with a local count).
// Prints an error and returns 1 if so.
static int macro_meets_local(renamer_t *r, size_t i) {
    const token_t *t = &r->toks[i];
    for (size_t p = 0; p < part_count(r->f); p++) {
        const cl_file_t *g = part_of(r->f, p);
        for (size_t m = 0; m < g->macro_count; m++) {
            if (!same_text(&g->macros[m], t)) continue;
            const token_t *d = &g->tokens.items[g->macro_line[m]];
            const char *c = g->macros[m].start + g->macros[m].len;
            const char *end = d->start + d->len;
            const char *params = NULL, *params_end = NULL;
            if (c < end && *c == '(') {               // #define F(a, b) ...
                params = c + 1;
                params_end = memchr(c, ')', (size_t)(end - c));
                if (params_end) c = params_end + 1;
            }
            while (c < end) {
                if (*c == '"' || *c == '\'') {           // a string or char
                    char q = *c++;
                    while (c < end && *c != q) c += *c == '\\' ? 2 : 1;
                    c++;
                    continue;
                }
                if (c + 1 < end && c[0] == '/' && (c[1] == '/' || c[1] == '*')) break;
                if (!is_word_char(*c) || (*c >= '0' && *c <= '9')) {
                    c++;
                    continue;
                }
                const char *w = c;
                while (c < end && is_word_char(*c)) c++;
                if (w > d->start && (w[-1] == '.' || w[-1] == '>')) continue;
                token_t name = *t;
                name.start = w;
                name.len = (size_t)(c - w);
                int is_param = 0;
                for (const char *q = params; q && q < params_end; ) {
                    while (q < params_end && !is_word_char(*q)) q++;
                    const char *e = q;
                    while (e < params_end && is_word_char(*e)) e++;
                    if ((size_t)(e - q) == name.len && memcmp(q, w, name.len) == 0) {
                        is_param = 1;
                    }
                    q = e;
                }
                if (is_param || !module_has(r->f, &name)) continue;
                for (size_t k = r->scope_count; k > 0; k--) {
                    if (!same_text(&r->toks[r->scope[k - 1]], &name)) continue;
                    char msg[300];
                    snprintf(msg, sizeof msg, "macro %.*s uses '%.*s', which "
                             "in it is module %s's %.*s, but here '%.*s' is a "
                             "local variable (C would use the local); rename "
                             "one of them", (int)t->len, t->start,
                             (int)name.len, w, r->f->module, (int)name.len, w,
                             (int)name.len, w);
                    error_at(r->f, i, msg);
                    return 1;
                }
            }
            return 0;
        }
    }
    return 0;
}
#line 767 "src/module.c-l"
// Does file g declare the name t at its top level (a function, a
// variable, a typedef, a struct / enum name or constant)?
static int top_declares(const cl_file_t *g, const token_t *t) {
    if (!g->tree) return 0;
    const token_t *toks = g->tokens.items;
    for (size_t k = 0; k < g->tree->kid_count; k++) {
        const node_t *n = g->tree->kids[k];
        if (n->kind == NODE_GENERIC_DEF) n = n->kids[0];
        if (n->kind == NODE_FUNC && n->name != NO_TOKEN && same_text(&toks[n->name], t)) {
            return 1;
        }
        if (n->kind != NODE_DECL) continue;
        for (size_t m = 0; m < n->name_count; m++) {
            if (same_text(&toks[n->names[m]], t)) return 1;
        }
        for (size_t j = n->first; j <= n->last; j++) {      // tags, constants
            if (same_text(&toks[j], t) && j > n->first &&
                (is_name(&toks[j - 1], "struct") || is_name(&toks[j - 1], "union") ||
                 is_name(&toks[j - 1], "enum") || is_punct(&toks[j - 1], "{") ||
                 is_punct(&toks[j - 1], ","))) {
                return 1;
            }
        }
    }
    return 0;
}
#line 794 "src/module.c-l"
// Name t (token i, not a local) is a private name of a module imported as
// _: an error, unless f or its C headers declare the name themselves.
// Returns 1 after printing it.
static int open_private(renamer_t *r, size_t i) {
    const token_t *t = &r->toks[i];
    for (size_t k = 0; k < r->f->imp_count; k++) {
        const cl_file_t *m = r->f->imp_modules[k];
        if (r->f->imp_prefixes[k] || !module_is_private(m, t)) continue;
        if (top_declares(r->f, t)) return 0;
        for (size_t h = 0; h < r->f->header_count; h++) {
            if (top_declares(r->f->headers[h], t)) return 0;
        }
        char msg[200];
        snprintf(msg, sizeof msg, "'%.*s' is private to module %s (it's "
                 "static)", (int)t->len, t->start, m->module);
        error_at(r->f, i, msg);
        return 1;
    }
    return 0;
}
#line 815 "src/module.c-l"
static void rename_any(renamer_t *r, size_t i, int scoped) {
    const token_t *t = &r->toks[i];
    if (t->kind != TOK_NAME || r->f->replace[i]) return;

    const char *module = NULL;
    if (r->f->module && module_has(r->f, t)) {
        module = r->f->c_module;
    } else {
        for (size_t k = 0; k < r->f->imp_count && !module; k++) {
            if (!r->f->imp_prefixes[k] && module_has_public(r->f->imp_modules[k], t)) {
                module = r->f->imp_modules[k]->c_module;
            }
        }
    }
    if (!module) {
        // a private name of a module imported as _ (not hidden by a local)
        for (size_t k = r->scope_count; k > 0; k--) {
            if (same_text(&r->toks[r->scope[k - 1]], t)) return;
        }
        if (scoped && !r->failed && open_private(r, i)) r->failed = 1;
        return;
    }

    for (size_t k = r->scope_count; scoped && k > 0; k--) {
        if (same_text(&r->toks[r->scope[k - 1]], t)) return;   // hidden
    }
    if (scoped && r->scope_count && module == r->f->c_module &&
        !r->failed && macro_meets_local(r, i)) {
        r->failed = 1;
    }
    r->f->replace[i] = c_name(module, t->start, t->len);
}
#line 851 "src/module.c-l"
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
#line 868 "src/module.c-l"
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
            if (r->toks[j].kind == TOK_NAME) rename_tag(r, j++);   // the tag
            if (is_punct(&r->toks[j], "{")) {
                size_t close = match(r->toks, j);
                if (tok_is(t, "enum")) {
                    // enum constants (RED) and names in their values
                    for (size_t k = j + 1; k < close; k++) rename_tok(r, k);
                } else {
                    scan_struct_body(r, j, close);
                }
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
#line 911 "src/module.c-l"
static void visit(renamer_t *r, const node_t *n) {
    size_t mark = r->scope_count;

    switch (n->kind) {
    case NODE_FUNC: {
        const node_t *body = n->kids[0];
        // its own name first: a parameter named like it (int twice(int
        // twice)) hides it only inside
        if (n->name != NO_TOKEN) rename_tok(r, n->name);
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
    case NODE_STRING:                // "%" PRIu64 "\n": a macro between
        for (size_t i = n->first; i <= n->last; i++) {
            if (r->toks[i].kind == TOK_NAME) rename_tok(r, i);
        }
        return;
    case NODE_TYPE:
        scan_tokens(r, n->first, n->last + 1, NULL, NO_TOKEN);
        return;
    case NODE_MEMBER:                // a.x: only a
        visit(r, n->kids[0]);
        return;
    case NODE_UNARY:                 // &&done: a label, not a module name
        if (tok_is(&r->toks[n->op], "&&")) return;
        for (size_t i = 0; i < n->kid_count; i++) visit(r, n->kids[i]);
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
#line 966 "src/module.c-l"
// The C name for the name s (n chars) in a # line of f, or NULL: f's own
// module name, or a name from a module imported as _.
static char *directive_c_name(const cl_file_t *f, const char *s, size_t n) {
    token_t t = {0};
    t.kind = TOK_NAME;
    t.start = s;
    t.len = n;
    if (f->module && module_has(f, &t)) return c_name(f->c_module, s, n);
    for (size_t k = 0; k < f->imp_count; k++) {
        if (!f->imp_prefixes[k] && module_has_public(f->imp_modules[k], &t)) {
            return c_name(f->imp_modules[k]->c_module, s, n);
        }
    }
    return NULL;
}
#line 982 "src/module.c-l"
// Module names inside # lines (#define MAX 8, #if MAX > 4, list.MAX in a
// macro's body): their C names, like in the code. Not a macro's own
// parameters (#define SQ(x) ...), strings, comments, or a.field.
static void rename_directive(cl_file_t *f, size_t i) {
    const token_t *t = &f->tokens.items[i];
    const char *c = t->start, *end = t->start + t->len;
    const char *rest;
    if (directive_word(t, "include", &rest) || directive_word(t, "import", &rest) ||
        directive_word(t, "pragma", &rest) || directive_word(t, "line", &rest) ||
        directive_word(t, "error", &rest) || directive_word(t, "warning", &rest)) {
        return;
    }
    // #define NAME(a, b): its parameters
    const char *params = NULL, *params_end = NULL;
    if (directive_word(t, "define", &rest)) {
        const char *p = rest;
        while (p < end && is_word_char(*p)) p++;
        if (p < end && *p == '(') {
            params = p + 1;
            params_end = memchr(p, ')', (size_t)(end - p));
        }
    }
    strbuf_t b = {0};
    int changed = 0, first_word = 1;
    while (c < end) {
        if (*c == '"' || *c == '\'') {                 // a string or char
            char q = *c;
            const char *s = c++;
            while (c < end && *c != q) c += *c == '\\' ? 2 : 1;
            if (c < end) c++;
            strbuf_add(&b, s, (size_t)(c - s));
            continue;
        }
        if (c + 1 < end && c[0] == '/' && (c[1] == '*' || c[1] == '/')) {
            strbuf_add(&b, c, (size_t)(end - c));      // a comment: the rest
            break;
        }
        if (!is_word_char(*c) || (*c >= '0' && *c <= '9')) {
            strbuf_add(&b, c, 1);
            c++;
            continue;
        }
        const char *w = c;
        while (c < end && is_word_char(*c)) c++;
        size_t n = (size_t)(c - w);
        char *name = NULL;
        int after_member = w > t->start && (w[-1] == '.' || (w[-1] == '>' && w > t->start + 1 && w[-2] == '-'));
        if (first_word) {
            first_word = 0;                              // define, if, ...
        } else if (c < end && *c == '.' && c + 1 < end && is_word_char(c[1])) {
            // list.MAX: an imported module's name
            const cl_file_t *m = module_for_prefix(f, w, n);
            const char *x = c + 1;
            const char *xe = x;
            while (xe < end && is_word_char(*xe)) xe++;
            token_t xt = {0};
            xt.start = x;
            xt.len = (size_t)(xe - x);
            if (m && module_has_public(m, &xt)) {
                name = c_name(m->c_module, x, xt.len);
                c = xe;
            }
        } else if (!after_member) {
            int is_param = 0;
            for (const char *p = params; p && p < params_end; ) {
                while (p < params_end && !is_word_char(*p)) p++;
                const char *q = p;
                while (q < params_end && is_word_char(*q)) q++;
                if ((size_t)(q - p) == n && n && memcmp(p, w, n) == 0) is_param = 1;
                p = q;
            }
            if (!is_param && !(w > params && w < params_end)) {
                name = directive_c_name(f, w, n);
            }
        }
        if (name) {
            strbuf_add_str(&b, name);
            free(name);
            changed = 1;
        } else {
            strbuf_add(&b, w, (size_t)(c - w));
        }
    }
    if (changed) {
        free(f->replace[i]);
        f->replace[i] = b.data;
    } else {
        strbuf_free(&b);
    }
}
#line 1073 "src/module.c-l"
int module_renames(cl_file_t *f) {
    f->replace = calloc(f->tokens.count, sizeof *f->replace);
    if (!f->replace) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }

    // c.free: C's own free (nothing renames it)
    for (size_t i = 0; f->c_global && i < f->tokens.count; i++) {
        if (f->c_global[i]) {                    // "c.free" -> free
            token_t t = f->tokens.items[i];
            const char *dot = memchr(t.start, '.', t.len);
            t.len -= (size_t)(dot + 1 - t.start);
            t.start = dot + 1;
            f->replace[i] = token_string(&t);
        }
    }

    // bs.set  ->  cl_module_bitset_set   (in any file)
    int open_imports = 0;
    for (size_t i = 0; i < f->imp_count; i++) {
        if (!f->imp_prefixes[i]) open_imports = 1;
    }
    for (size_t i = 0; i < f->tokens.count; i++) {
        const token_t *t = &f->tokens.items[i];
        const char *dot = t->kind == TOK_NAME ? memchr(t->start, '.', t->len) : NULL;
        if (!dot) continue;
        const cl_file_t *m = module_for_prefix(f, t->start,
                                               (size_t)(dot - t->start));
        if (!m) continue;
        f->replace[i] = c_name(m->c_module, dot + 1,
                               (size_t)(t->start + t->len - dot - 1));
    }

    // A module file's own top-level names, and names from "as _" modules.
    int failed = 0;
    if (f->module || open_imports) {
        renamer_t r = {f, f->tokens.items, NULL, 0, 0, 0, 0};
        visit(&r, f->tree);
        free(r.scope);
        failed = r.failed;
    }

    // ... and inside # lines (#define, #if)
    if (f->module || f->imp_count) {
        for (size_t i = 0; i < f->tokens.count; i++) {
            if (f->tokens.items[i].kind == TOK_DIRECTIVE) rename_directive(f, i);
        }
    }
    return !failed;
}
