#include "generics.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"
#include "module.h"
#include "typeinfo.h"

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

const node_t *generic_in(const cl_file_t *g, const token_t *t, int want_struct,
                         const cl_file_t **owner) {
    for (size_t p = 0; p < part_count(g); p++) {
        const node_t *def = find_generic_kind(part_of(g, p), t, want_struct);
        if (def) {
            *owner = part_of(g, p);
            return def;
        }
    }
    return NULL;
}

const node_t *generic_lookup(const cl_file_t *f, size_t tok, int want_struct,
                             const cl_file_t **owner) {
    const token_t *t = &f->tokens.items[tok];
    const char *dot = memchr(t->start, '.', t->len);
    if (dot) {                                   // list.push
        size_t plen = (size_t)(dot - t->start);
        token_t rest = *t;
        rest.start = dot + 1;
        rest.len = t->len - plen - 1;
        for (size_t k = 0; k < f->imp_count; k++) {
            const char *p = f->imp_prefixes[k];
            if (p && strlen(p) == plen && memcmp(p, t->start, plen) == 0) {
                return generic_in(f->imp_modules[k], &rest, want_struct, owner);
            }
        }
        return NULL;
    }
    const node_t *def = generic_in(f, t, want_struct, owner);   // f's module
    if (def) return def;
    // push from a module imported "as _" (its names are used plainly)
    for (size_t k = 0; k < f->imp_count; k++) {
        const cl_file_t *m = f->imp_modules[k];
        if (f->imp_prefixes[k] || !m->module) continue;
        const cl_file_t *o;
        def = generic_in(m, t, want_struct, &o);
        if (def && !module_is_private(m, t)) {
            *owner = o;
            return def;
        }
    }
    return NULL;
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

static int is_word_char(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_';
}

void type_text_add(strbuf_t *b, const char *s, size_t n) {
    if (n == 0) return;
    if (b->len) {
        char last = b->data[b->len - 1];
        int word = is_word_char(s[0]) || s[0] == '.';
        if ((is_word_char(last) && (word || s[0] == '*' || s[0] == '(')) ||
            last == ',') {
            strbuf_add_str(b, " ");
        }
    }
    strbuf_add(b, s, n);
}

// text with clc's spaces (see type_text_add): "void ( * ) ( int )" ->
// "void (*)(int)". New memory.
static char *spaced_type(const char *text) {
    strbuf_t b = {0};
    const char *c = text;
    while (*c) {
        size_t n;
        if (*c == ' ') {
            c++;
            continue;
        }
        if (is_word_char(*c)) {
            n = 0;
            while (is_word_char(c[n])) n++;
        } else if (strncmp(c, "...", 3) == 0) {
            n = 3;
        } else {
            n = 1;
        }
        type_text_add(&b, c, n);
        c += n;
    }
    if (!b.data) strbuf_add(&b, "", 0);
    return b.data;
}

// In a type's text with clc's spaces: where "(*)" is (a function
// pointer: "void (*)(int)"), or NULL.
static const char *fn_star(const char *text) {
    return strstr(text, "(*)");
}

static void add_mangled(strbuf_t *b, const char *type);

// The C name part of function pointer type text (clc's spaces):
// "int (*)(const void *, int)" -> "fn__int_of_const_void_p_and_int".
static void add_fn_mangled(strbuf_t *b, const char *text) {
    const char *star = fn_star(text);
    size_t rlen = (size_t)(star - text);
    while (rlen > 0 && text[rlen - 1] == ' ') rlen--;
    char *ret = malloc(rlen + 1);
    if (!ret) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    memcpy(ret, text, rlen);
    ret[rlen] = '\0';
    strbuf_add_str(b, "fn__");
    add_mangled(b, ret);
    free(ret);
    strbuf_add_str(b, "_of");

    // the parameters: inside the ( ) after (*)
    const char *p = star + 3;
    if (*p != '(') return;
    p++;
    const char *end = text + strlen(text) - 1;       // the last )
    int first = 1;
    while (p < end) {
        const char *q = p;
        int depth = 0;
        while (q < end && !(depth == 0 && *q == ',')) {
            if (*q == '(') depth++;
            if (*q == ')') depth--;
            q++;
        }
        while (*p == ' ') p++;
        size_t len = (size_t)(q - p);
        char *one = malloc(len + 1);
        if (!one) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        memcpy(one, p, len);
        one[len] = '\0';
        strbuf_add_str(b, first ? "_" : "_and_");
        first = 0;
        if (fn_star(one)) add_fn_mangled(b, one);
        else if (strcmp(one, "...") == 0) strbuf_add_str(b, "more");
        else add_mangled(b, one);
        free(one);
        p = q < end ? q + 1 : q;
    }
}

// A version's type as one word: a function pointer type's typedef name
// (fn__void_of_int), else the text itself. New memory.
static char *type_word(const char *text) {
    char *spaced = spaced_type(text);
    if (!fn_star(spaced)) {
        free(spaced);
        return copy_str(text);
    }
    strbuf_t b = {0};
    add_fn_mangled(&b, spaced);
    free(spaced);
    return b.data;
}

const char *generic_version(cl_file_t *f, const cl_file_t *owner,
                            const node_t *def, const type_t *const *args,
                            size_t item);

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

static void check_types(walker_t *w, const type_t *t, size_t at);
static void check_name(walker_t *w, const ty_name_t *n, size_t at);
static void tree_versions(cl_file_t *f, const type_t *t, size_t item);

char *generic_version_name(const cl_file_t *owner, const node_t *def,
                           char *const *types) {
    const token_t *name = &owner->tokens.items[generic_name_token(owner, def)];
    strbuf_t cname = {0};
    if (owner->module) {                         // cl_module_list_push__int
        strbuf_add_str(&cname, "cl_module_");
        strbuf_add_str(&cname, owner->c_module);
        strbuf_add_str(&cname, "_");
    }
    strbuf_add(&cname, name->start, name->len);
    for (size_t i = 0; i < def->name_count; i++) {
        strbuf_add_str(&cname, "__");
        char *word = type_word(types[i]);         // void (*)(int): fn__void_of_int
        add_mangled(&cname, word);
        free(word);
    }
    return cname.data;
}

char *generic_version_name_of(const cl_file_t *owner, const node_t *def,
                              const type_t *const *args) {
    char *texts[MAX_TYPE_PARAMS];
    size_t count = def->name_count < MAX_TYPE_PARAMS ? def->name_count : MAX_TYPE_PARAMS;
    for (size_t i = 0; i < count; i++) {
        strbuf_t b = {0};
        if (owner == cl_slices) type_elem_c_spelling(args[i], &b);
        else type_c_spelling(args[i], &b);
        texts[i] = b.data;
    }
    char *name = generic_version_name(owner, def, texts);
    for (size_t i = 0; i < count; i++) free(texts[i]);
    return name;
}

// The versions the types in tree t need: [int]pair, int[..] (also
// inside pointers, parameters, other generics' types).
static void tree_versions(cl_file_t *f, const type_t *t, size_t item) {
    for (; t; t = t->elem) {
        for (size_t k = 0; k < t->param_count; k++) {
            tree_versions(f, t->params[k].type, item);
        }
        if (t->kind == TY_GENERIC && t->def_file) {
            const node_t *def = generic_def_of(t->def_file, t->def_tok);
            if (def) {
                generic_version(f, t->def_file, def,
                                (const type_t *const *)t->args, item);
            }
        } else if (t->kind == TY_SLICE && slice_generic("slice")) {
            const type_t *args[1] = {t->elem};
            generic_version(f, cl_slices, slice_generic("slice"), args, item);
            return;                              // (its element: done there)
        }
    }
}

const char *generic_version(cl_file_t *f, const cl_file_t *owner,
                            const node_t *def, const type_t *const *args,
                            size_t item) {
    // the versions its types need come first
    size_t count = def->name_count < MAX_TYPE_PARAMS ? def->name_count : MAX_TYPE_PARAMS;
    for (size_t i = 0; i < count; i++) tree_versions(f, args[i], item);

    // its C name: max__int, pair__int__char_p
    char *cname = generic_version_name_of(owner, def, args);
    for (size_t i = 0; i < f->instance_count; i++) {
        if (strcmp(f->instances[i].name, cname) == 0) {   // already there
            free(cname);
            if (item < f->instances[i].first_item) f->instances[i].first_item = item;
            return f->instances[i].name;
        }
    }

    instance_t v = {owner, def, NULL, def->name_count, cname, item,
                    NULL, NULL, 0, 0, 0};
    v.args = malloc(def->name_count * sizeof *v.args);
    if (!v.args) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    for (size_t i = 0; i < count; i++) v.args[i] = args[i];
    add_version(f, v);
    return f->instances[f->instance_count - 1].name;
}

// ------------------------------------------------------------------
// Slices: T[..] is [T]slice from clc's slice code
// ------------------------------------------------------------------

const node_t *slice_generic(const char *name) {
    const cl_file_t *g = cl_slices;
    if (!g || !g->tree) return NULL;
    size_t n = strlen(name);
    for (size_t i = 0; i < g->tree->kid_count; i++) {
        const node_t *d = g->tree->kids[i];
        if (d->kind != NODE_GENERIC_DEF) continue;
        const token_t *t = &g->tokens.items[generic_name_token(g, d)];
        if (t->len == n && memcmp(t->start, name, n) == 0) return d;
    }
    return NULL;
}

char *slice_version_name(const char *elem) {
    const node_t *def = slice_generic("slice");
    char *types[1] = {(char *)elem};
    return generic_version_name(cl_slices, def, types);
}

// ------------------------------------------------------------------
// The types of a file: its c-like ones are checked, their nodes marked
// (NODE_CLIKE: emit.c writes them from their trees), their versions made
// ------------------------------------------------------------------

static int is_punct_tok(const token_t *t, const char *s) {
    return t->kind == TOK_PUNCT && tok_is(t, s);
}

// [int]max: checks it and adds the version (once). emit.c writes it as
// max__int.
static void version_use(walker_t *w, node_t *n) {
    cl_file_t *f = w->f;
    const token_t *name = &f->tokens.items[n->name];
    char msg[256];

    const cl_file_t *owner;
    const node_t *g = generic_lookup(f, n->name, 0, &owner);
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

    const type_t *types[MAX_TYPE_PARAMS];
    for (size_t i = 0; i < n->kid_count && i < MAX_TYPE_PARAMS; i++) {
        types[i] = type_written(f, n->kids[i]->first, n->kids[i]->last + 1);
        if (!types[i]) {
            fail(w, n->kids[i]->first, "expected a type in [ ]");
            return;
        }
        check_types(w, types[i], n->kids[i]->first);
    }
    n->flags |= NODE_CLIKE;
    // (inside a generic: made per version, see generic_expand)
    if (!w->in_generic && !w->failed) generic_version(f, owner, g, types, w->item);
}

// The types in tree t (of the name at token `at`, or where it starts):
// says what is wrong with them, or not supported yet.
static void check_types(walker_t *w, const type_t *t, size_t at) {
    const token_t *toks = w->f->tokens.items;
    char msg[256];
    for (; t && !w->failed; t = t->elem) {
        for (size_t k = 0; k < t->param_count; k++) {
            const ty_name_t *p = &t->params[k];
            check_name(w, p, p->name != NO_TOKEN ? p->name : t->first);
        }
        for (size_t k = 0; k < t->arg_count; k++) check_types(w, t->args[k], at);
        if (t->kind == TY_GENERIC && !t->def_file && t->file == w->f) {
            const cl_file_t *owner;
            const node_t *def = generic_lookup(w->f, t->name, 1, &owner);
            const token_t *name = &toks[t->name];
            if (!def) {
                snprintf(msg, sizeof msg, "%.*s is not a generic struct (one "
                         "declared with [T] in front)", (int)name->len, name->start);
                fail(w, t->name, msg);
            } else {
                snprintf(msg, sizeof msg, "%.*s takes %zu type%s in [ ], not %zu",
                         (int)name->len, name->start, def->name_count,
                         def->name_count == 1 ? "" : "s", t->arg_count);
                fail(w, t->open, msg);
            }
        }
        if (t->kind != TY_SLICE || !t->elem) continue;
        const type_t *base = t->elem;
        while (base->elem) base = base->elem;
        if (t->elem->kind == TY_ARRAY) {
            fail(w, at, "a slice of arrays (int a[..][3]) is not supported yet");
        } else if (w->in_generic && t->elem->kind == TY_SLICE) {
            fail(w, at, "a slice of slices inside a generic is not supported yet");
        } else if (w->in_generic && base->kind == TY_GENERIC) {
            fail(w, at, "a slice of a generic struct inside a generic is not "
                 "supported yet");
        }
    }
}

// One declared name (or a parameter) and its type.
static void check_name(walker_t *w, const ty_name_t *n, size_t at) {
    const token_t *toks = w->f->tokens.items;
    const type_t *t = n->type;
    // int[..] a: a declaration has the [..] after the name, like an array
    if (n->name != NO_TOKEN && t->kind == TY_SLICE && t->prefix && t->file == w->f) {
        const type_t *base = t;
        while (base->elem) base = base->elem;
        strbuf_t type = {0};
        for (size_t i = base->first; i < t->first; i++) {
            static const char *const storage[] = {
                "static", "extern", "typedef", "inline", "__inline", "register",
                "auto", "_Thread_local", "thread_local", "constexpr", "_Noreturn",
                "__extension__",
            };
            int skip = 0;
            for (size_t k = 0; k < sizeof storage / sizeof storage[0]; k++) {
                if (toks[i].kind == TOK_NAME && tok_is(&toks[i], storage[k])) skip = 1;
            }
            if (skip) continue;
            if (type.len) strbuf_add_str(&type, " ");
            strbuf_add(&type, toks[i].start, toks[i].len);
        }
        char msg[256];
        snprintf(msg, sizeof msg, "write %s %.*s[..]: the [..] goes after the "
                 "name, like an array's size", type.data ? type.data : "",
                 (int)toks[n->name].len, toks[n->name].start);
        strbuf_free(&type);
        fail(w, t->first, msg);
        return;
    }
    check_types(w, t, at);
}

// The slice a name's type starts with, under its arrays and *: int
// a[3][..] is an array of slices. NULL if there is none.
static const type_t *top_slice(const type_t *t) {
    while (t && (t->kind == TY_ARRAY || t->kind == TY_POINTER)) t = t->elem;
    return t && t->kind == TY_SLICE ? t : NULL;
}

// The declaration in tokens first .. end - 1 (in node host: a
// declaration, a function's head, a struct's field). Returns 1 if it has
// c-like types.
static int decl_use(walker_t *w, node_t *host, size_t first, size_t end) {
    cl_file_t *f = w->f;
    const token_t *toks = f->tokens.items;
    ty_decl_t d;
    if (!type_read_decl(f, first, end, &d)) return 0;    // (a macro: copied)

    int clike = 0;
    for (size_t k = 0; k < d.count && !w->failed; k++) {
        const ty_name_t *n = &d.names[k];
        check_name(w, n, n->name != NO_TOKEN ? n->name : first);
        if (ty_is_clike(n->type)) clike = 1;
    }
    // the fields of a struct body are declarations too
    int fields = 0;
    if (d.base->body != NO_TOKEN && d.base->tag != TAG_ENUM) {
        size_t pos = d.base->body + 1, ff, fe;
        while (!w->failed && ty_next_field(f, &pos, &ff, &fe)) {
            if (decl_use(w, host, ff, fe)) fields = 1;
        }
    }
    size_t at = d.count && d.names[0].name != NO_TOKEN ? d.names[0].name : first;
    if (clike && !w->failed) {
        // C writes each name of a c-like declaration on its own
        // (int a[..], b;  ->  slice__int a; int b;). Where it can't:
        int in_for = first >= 2 && is_punct_tok(&toks[first - 1], "(") &&
                     toks[first - 2].kind == TOK_NAME && tok_is(&toks[first - 2], "for");
        if (d.base->body != NO_TOKEN) {
            fail(w, at, "write the struct on its own: its declaration has "
                 "slices and other names");
        } else if (in_for) {                     // one declaration only
            strbuf_t leaf0 = {0};
            for (size_t k = 0; k < d.count && !w->failed; k++) {
                strbuf_t leaf = {0}, decl = {0};
                ty_print_parts(d.names[k].type, NULL, TY_EMIT, &leaf, &decl);
                if (k == 0) {
                    strbuf_add(&leaf0, leaf.data ? leaf.data : "", leaf.len);
                } else if (leaf.len != leaf0.len ||
                           (leaf.len && memcmp(leaf.data, leaf0.data, leaf.len) != 0)) {
                    fail(w, at, "declare the slice before the for: here C "
                         "allows one declaration only");
                }
                strbuf_free(&leaf);
                strbuf_free(&decl);
            }
            strbuf_free(&leaf0);
        }
        for (size_t k = 0; k < d.count && !w->failed && w->in_generic && d.count > 1; k++) {
            if (top_slice(d.names[k].type)) {
                fail(w, d.names[k].name != NO_TOKEN ? d.names[k].name : first,
                     "inside a generic, declare each slice on its own");
            }
        }
    }
    // the versions its types need (inside a generic: per version, see
    // generic_expand)
    for (size_t k = 0; k < d.count && !w->failed && !w->in_generic; k++) {
        tree_versions(f, d.names[k].type, w->item);
    }
    ty_decl_free(&d);
    return clike || fields;
}

static void visit(walker_t *w, node_t *n) {
    cl_file_t *f = w->f;
    if (w->failed) return;
    switch (n->kind) {
    case NODE_INSTANCE:
        version_use(w, n);
        return;
    case NODE_NAME: {
        const cl_file_t *owner;
        const token_t *t = &f->tokens.items[n->first];
        if (generic_lookup(f, n->first, 0, &owner)) {
            char msg[256];
            snprintf(msg, sizeof msg, "%.*s is generic: write which version, "
                     "like [int]%.*s(...)", (int)t->len, t->start,
                     (int)t->len, t->start);
            fail(w, n->first, msg);
        }
        return;
    }
    case NODE_CALL: {
        // max(a, b): types.c works out T from the arguments
        const cl_file_t *owner;
        if (n->kids[0]->kind == NODE_NAME &&
            generic_lookup(f, n->kids[0]->first, 0, &owner)) {
            for (size_t i = 1; i < n->kid_count; i++) visit(w, n->kids[i]);
            return;
        }
        break;
    }
    case NODE_TYPE: {                    // a cast, sizeof(type), ...
        const type_t *t = type_written(f, n->first, n->last + 1);
        if (!t) return;
        check_types(w, t, n->first);
        if (ty_is_clike(t)) n->flags |= NODE_CLIKE;
        if (!w->in_generic && !w->failed) tree_versions(f, t, w->item);
        return;
    }
    case NODE_DECL:
        if (decl_use(w, n, n->first, n->last + 1)) n->flags |= NODE_CLIKE;
        break;
    case NODE_FUNC:                      // its head, up to the body's {
        if (decl_use(w, n, n->first, n->kids[0]->first)) n->flags |= NODE_CLIKE;
        break;
    default:
        break;
    }
    for (size_t i = 0; i < n->kid_count; i++) visit(w, n->kids[i]);
    for (size_t i = 0; n->defaults && i < n->param_count; i++) {
        if (n->defaults[i]) visit(w, n->defaults[i]);
    }
}

int generic_versions(cl_file_t *f) {
    walker_t w = {f, 0, 0, 0};
    for (size_t i = 0; i < f->tree->kid_count; i++) {
        node_t *item = f->tree->kids[i];
        w.item = i;
        w.in_generic = item->kind == NODE_GENERIC_DEF;
        visit(&w, item);
    }
    return !w.failed;
}

// ------------------------------------------------------------------
// Generics inside generics
// ------------------------------------------------------------------

void generic_inner_use(cl_file_t *f, const node_t *outer, size_t first,
                       size_t last, int name_on_first, const cl_file_t *owner,
                       const node_t *target, const type_t *const *types,
                       size_t count) {
    if (f->inner_count == f->inner_cap) {
        f->inner_cap = f->inner_cap ? f->inner_cap * 2 : 8;
        inner_use_t *l = realloc(f->inner, f->inner_cap * sizeof *l);
        if (!l) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        f->inner = l;
    }
    inner_use_t u = {outer, first, last, name_on_first, target, owner, NULL, count,
                     NULL};
    u.types = malloc(count * sizeof *u.types);
    if (!u.types) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    for (size_t i = 0; i < count; i++) u.types[i] = types[i];
    f->inner[f->inner_count++] = u;
}

char *generic_text(const char *text, const type_t *const *types, size_t count) {
    strbuf_t b = {0};
    for (const char *c = text; *c; c++) {
        size_t k = *c == CL_TYPE_MARK && c[1] ? (size_t)(c[1] - 'a') : count;
        if (*c != CL_TYPE_MARK) {
            strbuf_add(&b, c, 1);
        } else if (k < count && types[k]) {
            ty_print(types[k], NULL, TY_EMIT, &b);
            c++;
        } else {
            strbuf_add_str(&b, "?");
            if (c[1]) c++;
        }
    }
    if (!b.data) strbuf_add(&b, "", 0);
    return b.data;
}

void generic_inner_text(cl_file_t *f, const node_t *outer, size_t tok, int after,
                        const char *text, const type_t *const *types,
                        size_t count) {
    if (f->inner_text_count == f->inner_text_cap) {
        f->inner_text_cap = f->inner_text_cap ? f->inner_text_cap * 2 : 8;
        inner_text_t *l = realloc(f->inner_texts, f->inner_text_cap * sizeof *l);
        if (!l) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        f->inner_texts = l;
    }
    inner_text_t u = {outer, tok, after, copy_str(text), NULL, count};
    u.types = malloc((count ? count : 1) * sizeof *u.types);
    if (!u.types) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    for (size_t i = 0; i < count; i++) u.types[i] = types[i];
    f->inner_texts[f->inner_text_count++] = u;
}

void generic_inner_suffix(cl_file_t *f, const char *suffix) {
    if (f->inner_count) f->inner[f->inner_count - 1].suffix = copy_str(suffix);
}

static int version_index(const cl_file_t *f, const char *name) {
    for (size_t i = 0; i < f->instance_count; i++) {
        if (strcmp(f->instances[i].name, name) == 0) return (int)i;
    }
    return -1;
}

// In version v's copy, token tok is written as text.
static void map_token(instance_t *v, size_t tok, const char *text) {
    for (size_t i = 0; i < v->map_count; i++) {
        if (v->map_tok[i] == tok) {
            free(v->map_text[i]);
            v->map_text[i] = copy_str(text);
            return;
        }
    }
    if (v->map_count == v->map_cap) {
        v->map_cap = v->map_cap ? v->map_cap * 2 : 8;
        size_t *t = realloc(v->map_tok, v->map_cap * sizeof *t);
        char **x = realloc(v->map_text, v->map_cap * sizeof *x);
        if (!t || !x) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        v->map_tok = t;
        v->map_text = x;
    }
    v->map_tok[v->map_count] = tok;
    v->map_text[v->map_count] = copy_str(text);
    v->map_count++;
}

// Moves version `from` to place `to` (to < from), keeping the rest in order.
static void move_version(cl_file_t *f, size_t from, size_t to) {
    instance_t v = f->instances[from];
    memmove(&f->instances[to + 1], &f->instances[to], (from - to) * sizeof v);
    f->instances[to] = v;
}

// Moves version `name` before version `before` if it comes after it (a
// struct must be written before what holds it). Sets *moved then.
static void put_before(cl_file_t *f, const char *name, const char *before,
                       int *moved) {
    int j = version_index(f, name), at = version_index(f, before);
    if (at >= 0 && j > at) {
        move_version(f, (size_t)j, (size_t)at);
        *moved = 1;
    }
}

// The versions the types in tree t need (like tree_versions), each
// before version `before`.
static void need_tree(cl_file_t *f, const type_t *t, size_t item,
                      const char *before, int *moved) {
    for (; t; t = t->elem) {
        for (size_t k = 0; k < t->param_count; k++) {
            need_tree(f, t->params[k].type, item, before, moved);
        }
        const node_t *def = NULL;
        const cl_file_t *owner = NULL;
        const type_t *const *args = NULL;
        const type_t *elem[1] = {t->elem};
        if (t->kind == TY_GENERIC && t->def_file) {
            owner = t->def_file;
            def = generic_def_of(owner, t->def_tok);
            args = (const type_t *const *)t->args;
        } else if (t->kind == TY_SLICE) {
            owner = cl_slices;
            def = slice_generic("slice");
            args = elem;
        }
        if (!def) continue;
        for (size_t k = 0; k < def->name_count; k++) {
            need_tree(f, args[k], item, before, moved);
        }
        char *name = copy_str(generic_version(f, owner, def, args, item));
        put_before(f, name, before, moved);
        free(name);
        if (t->kind == TY_SLICE) return;         // (its element: done)
    }
}

typedef struct {
    cl_file_t *f;                // the file that gets the versions
    const cl_file_t *o;          // the generic's file
    const node_t *def;           // the generic, and this version's types
    const type_t *const *args;
    size_t item;
    const char *before;          // this version's name
    int moved;
} expand_t;

static const type_t *with_types(const expand_t *x, const type_t *t) {
    return type_substitute(x->o, x->def, x->args, t);
}

static void expand_decl(expand_t *x, size_t first, size_t end) {
    ty_decl_t d;
    if (!type_read_decl(x->o, first, end, &d)) return;
    for (size_t k = 0; k < d.count; k++) {
        need_tree(x->f, with_types(x, d.names[k].type), x->item, x->before, &x->moved);
    }
    if (d.base->body != NO_TOKEN && d.base->tag != TAG_ENUM) {   // its fields
        size_t pos = d.base->body + 1, ff, fe;
        while (ty_next_field(x->o, &pos, &ff, &fe)) expand_decl(x, ff, fe);
    }
    ty_decl_free(&d);
}

// The versions the copy of a generic needs for the c-like types in node
// n (and below it), with T as this version's type: [T]pair is [int]pair.
static void expand_node(expand_t *x, const node_t *n) {
    if (n->flags & NODE_CLIKE) {
        if (n->kind == NODE_TYPE) {
            const type_t *t = type_written(x->o, n->first, n->last + 1);
            need_tree(x->f, with_types(x, t), x->item, x->before, &x->moved);
            return;
        }
        if (n->kind == NODE_INSTANCE) {          // [T]max: [int]max
            const cl_file_t *owner;
            const node_t *g = generic_lookup(x->o, n->name, 0, &owner);
            const type_t *types[MAX_TYPE_PARAMS];
            if (!g || n->kid_count != g->name_count) return;
            for (size_t k = 0; k < n->kid_count && k < MAX_TYPE_PARAMS; k++) {
                const node_t *kid = n->kids[k];
                types[k] = with_types(x, type_written(x->o, kid->first, kid->last + 1));
                need_tree(x->f, types[k], x->item, x->before, &x->moved);
            }
            generic_version(x->f, owner, g, types, x->item);
            return;
        }
        if (n->kind == NODE_DECL) expand_decl(x, n->first, n->last + 1);
        if (n->kind == NODE_FUNC) expand_decl(x, n->first, n->kids[0]->first);
    }
    for (size_t i = 0; i < n->kid_count; i++) expand_node(x, n->kids[i]);
}

int generic_expand(cl_file_t *f) {
    size_t steps = 0;
    for (size_t i = 0; i < f->instance_count;) {
        if (++steps > 100000) break;                 // a cycle: stop
        if (f->instances[i].expanded) {
            i++;
            continue;
        }
        const cl_file_t *o = f->instances[i].owner;  // the generic's file
        // the versions its own types need: [T]pair in its body, T[..]
        char *self = copy_str(f->instances[i].name);
        expand_t x = {f, o, f->instances[i].def,
                      (const type_t *const *)f->instances[i].args,
                      f->instances[i].first_item, self, 0};
        expand_node(&x, x.def->kids[0]);
        for (size_t u = 0; u < o->inner_text_count; u++) {   // and its texts'
            const inner_text_t *it = &o->inner_texts[u];
            for (size_t k = 0; k < it->type_count && it->outer == x.def; k++) {
                need_tree(f, with_types(&x, it->types[k]), x.item, self, &x.moved);
            }
        }
        free(self);
        int again = x.moved;                         // something moved before i
        for (size_t u = 0; u < o->inner_count && !again; u++) {
            const inner_use_t *use = &o->inner[u];
            if (use->outer != f->instances[i].def) continue;

            // its types with this version's: T -> int
            const type_t *types[MAX_TYPE_PARAMS];
            size_t n = use->type_count < MAX_TYPE_PARAMS ? use->type_count
                                                         : MAX_TYPE_PARAMS;
            for (size_t k = 0; k < n; k++) {
                types[k] = type_substitute(o, f->instances[i].def,
                                           f->instances[i].args, use->types[k]);
            }
            size_t item = f->instances[i].first_item;
            char *outer_name = copy_str(f->instances[i].name);
            int is_struct = use->target->kids[0]->kind != NODE_FUNC;

            // the name it gets (made if new; added at the end)
            const char *got = generic_version(f, use->target_owner, use->target,
                                              types, item);
            char *name = copy_str(got);

            // a struct must come before what uses it: move it before i
            int j = version_index(f, name);
            int at = version_index(f, outer_name);
            if (is_struct && j > at) {
                move_version(f, (size_t)j, (size_t)at);
                again = 1;
            }
            at = version_index(f, outer_name);
            instance_t *v = &f->instances[at];
            for (size_t t = use->first; t <= use->last; t++) {
                int named = use->name_on_first ? t == use->first : t == use->last;
                if (named && use->suffix) {          // push__int(&x
                    char *both = malloc(strlen(name) + strlen(use->suffix) + 1);
                    if (!both) {
                        fprintf(stderr, "clc: out of memory\n");
                        exit(1);
                    }
                    strcpy(both, name);
                    strcat(both, use->suffix);
                    map_token(v, t, both);
                    free(both);
                } else {
                    map_token(v, t, named ? name : "");
                }
            }
            free(name);
            free(outer_name);
        }
        if (!again) {
            // the texts with types in them, with this version's types
            for (size_t u = 0; u < o->inner_text_count; u++) {
                const inner_text_t *it = &o->inner_texts[u];
                instance_t *v = &f->instances[i];
                if (it->outer != v->def) continue;
                const type_t *types[26];
                size_t n = it->type_count < 26 ? it->type_count : 26;
                for (size_t k = 0; k < n; k++) {
                    types[k] = type_substitute(o, v->def, (const type_t *const *)v->args,
                                               it->types[k]);
                }
                char *text = generic_text(it->text, types, n);
                // around what the token is written as so far
                const token_t *t = &o->tokens.items[it->tok];
                const char *base = o->replace ? o->replace[it->tok] : NULL;
                for (size_t k = 0; k < v->map_count; k++) {
                    if (v->map_tok[k] == it->tok) base = v->map_text[k];
                }
                strbuf_t b = {0};
                if (!it->after) strbuf_add_str(&b, text);
                if (base) strbuf_add_str(&b, base);
                else strbuf_add(&b, t->start, t->len);
                if (it->after) strbuf_add_str(&b, text);
                map_token(v, it->tok, b.data);
                strbuf_free(&b);
                free(text);
            }
            f->instances[i].expanded = 1;
            i++;
        }
        // else: look at place i again (the moved struct is there now)
    }
    return 1;
}
