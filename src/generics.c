#include "generics.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"
#include "module.h"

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

// The typedef for function pointer type `text`, first used in item
// `item` of f: added to f->fn_types if new (written with the types).
static void use_fn_type(cl_file_t *f, const char *text, size_t item) {
    char *spaced = spaced_type(text);
    if (!fn_star(spaced)) {
        free(spaced);
        return;
    }
    char *name = type_word(spaced);
    for (size_t i = 0; i < f->fn_type_count; i++) {
        if (strcmp(f->fn_types[i].name, name) == 0) {
            if (item < f->fn_types[i].first_item) f->fn_types[i].first_item = item;
            free(name);
            free(spaced);
            return;
        }
    }
    if (f->fn_type_count == f->fn_type_cap) {
        f->fn_type_cap = f->fn_type_cap ? f->fn_type_cap * 2 : 4;
        fn_type_t *l = realloc(f->fn_types, f->fn_type_cap * sizeof *l);
        if (!l) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        f->fn_types = l;
    }
    f->fn_types[f->fn_type_count++] = (fn_type_t){name, spaced, item};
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

    char **types = malloc(n->kid_count * sizeof *types);
    if (!types) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    for (size_t i = 0; i < n->kid_count; i++) types[i] = type_c_text(f, n->kids[i]);
    if (w->in_generic) {
        // [T]max inside a generic: made per version (generic_expand)
        generic_inner_use(f, f->tree->kids[w->item], n->first, n->last, 1,
                          owner, g, types, n->kid_count);
        for (size_t i = 0; i < n->kid_count; i++) free(types[i]);
        free(types);
        return;
    }
    const char *cname = generic_version(f, owner, g, types, w->item);
    for (size_t i = 0; i < n->kid_count; i++) free(types[i]);
    free(types);

    // [int]max  ->  max__int
    set_token(f, n->first, cname);
    for (size_t i = n->first + 1; i <= n->last; i++) set_token(f, i, "");
}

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

const char *generic_version(cl_file_t *f, const cl_file_t *owner,
                            const node_t *def, char *const *types, size_t item) {
    // its C name: max__int, pair__int__char_p
    strbuf_t cname = {0};
    cname.data = generic_version_name(owner, def, types);
    cname.len = strlen(cname.data);
    for (size_t i = 0; i < def->name_count; i++) use_fn_type(f, types[i], item);
    for (size_t i = 0; i < f->instance_count; i++) {
        if (strcmp(f->instances[i].name, cname.data) == 0) {   // already there
            strbuf_free(&cname);
            if (item < f->instances[i].first_item) f->instances[i].first_item = item;
            return f->instances[i].name;
        }
    }

    instance_t v = {owner, def, NULL, def->name_count, cname.data, item,
                    NULL, NULL, 0, 0, 0};
    v.types = malloc(def->name_count * sizeof *v.types);
    if (!v.types) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    for (size_t i = 0; i < def->name_count; i++) v.types[i] = type_word(types[i]);
    add_version(f, v);
    return f->instances[f->instance_count - 1].name;
}

static void visit(walker_t *w, const node_t *n) {
    if (n->kind == NODE_INSTANCE) {
        version_use(w, n);
        return;
    }
    // max(a, b): types.c works out T from the arguments
    const cl_file_t *owner;
    if (n->kind == NODE_CALL && n->kids[0]->kind == NODE_NAME &&
        generic_lookup(w->f, n->kids[0]->first, 0, &owner)) {
        for (size_t i = 1; i < n->kid_count; i++) visit(w, n->kids[i]);
        return;
    }
    if (n->kind == NODE_NAME) {
        const token_t *t = &w->f->tokens.items[n->first];
        if (generic_lookup(w->f, n->first, 0, &owner)) {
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
                         const cl_file_t *owner, const node_t *def) {
    cl_file_t *f = w->f;
    const token_t *toks = f->tokens.items;
    size_t name = close + 1;
    char msg[256];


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

    if (w->in_generic) {
        // [T]pair inside a generic: made per version (generic_expand)
        generic_inner_use(f, f->tree->kids[w->item], open, name, 0, owner, def,
                          types, count);
    } else {
        // [int, char *]record  ->  record__int__char_p  (the name on the
        // last token, so the space after it stays: "... r")
        const char *cname = generic_version(f, owner, def, types, w->item);
        for (size_t i = open; i < name; i++) set_token(f, i, "");
        set_token(f, name, cname);
    }

done:
    for (size_t i = 0; i < count; i++) free(types[i]);
    return name + 1;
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

static int in_words(const token_t *t, const char *const *words, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (tok_is(t, words[i])) return 1;
    }
    return 0;
}

// Where the type before the [..] at `open` starts (not before `min`):
// int, const char *, struct point, unsigned long, ops.num, [int]pair,
// int[..] (a slice of slices). `open` if there is none.
static size_t slice_elem_start(const token_t *toks, size_t open, size_t min) {
    static const char *const type_words[] = {
        "void", "char", "short", "int", "long", "float", "double", "signed",
        "unsigned", "_Bool", "bool", "_Complex", "__int128", "struct", "union",
        "enum", "const", "volatile", "restrict", "__restrict", "_Atomic",
    };
    size_t i = open;
    int names = 0;                  // a typedef / tag / module type name seen
    while (i > min) {
        const token_t *t = &toks[i - 1];
        if (t->kind == TOK_PUNCT && tok_is(t, "*")) {
            i--;
        } else if (t->kind == TOK_PUNCT && tok_is(t, "]")) {
            // [..] before: a slice of slices; [int] before a name: [int]pair
            size_t o = i - 1;
            int depth = 0;
            for (;;) {
                if (toks[o].kind == TOK_PUNCT && tok_is(&toks[o], "]")) depth++;
                if (toks[o].kind == TOK_PUNCT && tok_is(&toks[o], "[") && --depth == 0) break;
                if (o == min) return i;
                o--;
            }
            if (o + 2 == i - 1 && tok_is(&toks[o + 1], "..")) {
                i = o;
            } else if (names && toks[i].kind == TOK_NAME) {
                return o;                            // [int]pair[..]
            } else {
                return i;
            }
        } else if (t->kind == TOK_NAME) {
            if (in_words(t, type_words, sizeof type_words / sizeof type_words[0])) {
                i--;
            } else if (!names && !is_type_word(t)) {
                names = 1;                           // point, size_t, ops.num
                i--;
            } else {
                return i;                            // static, a second name
            }
        } else {
            return i;
        }
    }
    return i;
}

// A token's C text so far: its replacement, or as written.
static void add_token_text(const cl_file_t *f, size_t i, strbuf_t *b) {
    const token_t *t = &f->tokens.items[i];
    const char *r = f->replace ? f->replace[i] : NULL;
    if (r && !r[0]) return;                          // [int]pair: only "pair__int"
    if (r) type_text_add(b, r, strlen(r));
    else type_text_add(b, t->start, t->len);
}

// Token tok of f gets C text `text` at the end (slice_names).
static void slice_set(cl_file_t *f, size_t tok, const char *text) {
    if (f->slice_use_count == f->slice_use_cap) {
        f->slice_use_cap = f->slice_use_cap ? f->slice_use_cap * 2 : 8;
        slice_use_t *l = realloc(f->slice_uses, f->slice_use_cap * sizeof *l);
        if (!l) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        f->slice_uses = l;
    }
    f->slice_uses[f->slice_use_count++] = (slice_use_t){tok, copy_str(text)};
}

static int is_punct_tok(const token_t *t, const char *s) {
    return t->kind == TOK_PUNCT && tok_is(t, s);
}

// [..] at i?
static int slice_mark_at(const token_t *toks, size_t i) {
    return is_punct_tok(&toks[i], "[") && is_punct_tok(&toks[i + 1], "..") &&
           is_punct_tok(&toks[i + 2], "]");
}

// The slice version for element type text elem: its name (owned by f).
// In a generic: NULL (made per version: see slice_type_tokens).
static const char *slice_name_for(walker_t *w, const char *elem) {
    char *types[1] = {(char *)elem};
    return generic_version(w->f, cl_slices, slice_generic("slice"), types, w->item);
}

// Tokens first..last (a type) are written as the slice of elem: the
// name on the last one, the rest "". In a generic, per version.
static void slice_type_tokens(walker_t *w, size_t first, size_t last, const char *elem) {
    if (w->in_generic) {
        char *types[1] = {(char *)elem};
        generic_inner_use(w->f, w->f->tree->kids[w->item], first, last, 0, cl_slices,
                          slice_generic("slice"), types, 1);
        return;
    }
    const char *name = slice_name_for(w, elem);
    for (size_t i = first; i < last; i++) slice_set(w->f, i, "");
    slice_set(w->f, last, name);
}

// A type with no name: elem[..] with the [ at `open` (a cast, sizeof,
// [int[..]]max, a return type int[..] f()). Its tokens recorded.
static void slice_use(walker_t *w, size_t open, size_t min) {
    cl_file_t *f = w->f;
    const token_t *toks = f->tokens.items;
    size_t first = slice_elem_start(toks, open, min);
    if (first == open) {
        fail(w, open, "expected a type before [..], like int[..]");
        return;
    }
    // int[..] a: a declaration has the [..] after the name, like an array
    const token_t *after = &toks[open + 3];
    if (after->kind == TOK_NAME && !is_punct_tok(&toks[open + 4], "(")) {
        strbuf_t type = {0};
        for (size_t i = first; i < open; i++) {
            if (type.len) strbuf_add_str(&type, " ");
            strbuf_add(&type, toks[i].start, toks[i].len);
        }
        char msg[256];
        snprintf(msg, sizeof msg, "write %s %.*s[..]: the [..] goes after the "
                 "name, like an array's size", type.data, (int)after->len, after->start);
        strbuf_free(&type);
        fail(w, open, msg);
        return;
    }

    // the element type's C text; a [..] inside it: that slice's name
    strbuf_t b = {0};
    for (size_t i = first; i < open; i++) {
        if (is_punct_tok(&toks[i], "[")) {
            if (w->in_generic) {
                fail(w, i, tok_is(&toks[i + 1], "..")
                     ? "a slice of slices inside a generic is not supported yet"
                     : "a slice of a generic struct inside a generic is not "
                       "supported yet");
                strbuf_free(&b);
                return;
            }
            if (slice_mark_at(toks, i)) {
                const char *name = slice_name_for(w, b.data ? b.data : "");
                strbuf_free(&b);
                strbuf_add_str(&b, name);
                i += 2;
                continue;
            }
        }
        add_token_text(f, i, &b);
    }
    slice_type_tokens(w, first, open + 2, b.data ? b.data : "");
    strbuf_free(&b);
}

static int is_storage_word(const token_t *t) {
    static const char *const words[] = {
        "static", "extern", "typedef", "inline", "__inline", "register", "auto",
        "_Thread_local", "thread_local", "constexpr", "_Noreturn", "__extension__",
    };
    return t->kind == TOK_NAME && in_words(t, words, sizeof words / sizeof words[0]);
}

static int is_qualifier_word(const token_t *t) {
    return t->kind == TOK_NAME && (tok_is(t, "const") || tok_is(t, "volatile") ||
                                   tok_is(t, "restrict") || tok_is(t, "__restrict"));
}

// One declarator of a declaration: int *a[3][..]  /  int (*p)[..]
typedef struct {
    size_t first, end;     // its tokens (after the , before it)
    size_t name;
    size_t start;          // where it starts: its * and (
    size_t stars_end;      // its element's *: start .. stars_end - 1
    size_t groups;         // its first [ after the name (and the ) of (*p))
    int slices;            // how many [..] (the last ones)
    int bad;               // [..] before an array size: int a[..][3]
} declarator_t;

static void read_declarator(const token_t *toks, size_t first, size_t end,
                            declarator_t *d) {
    memset(d, 0, sizeof *d);
    d->first = first;
    d->end = end;
    d->name = declarator_name(toks, first, end);
    if (d->name == NO_TOKEN) return;
    size_t i = d->name;
    while (i > first && (is_punct_tok(&toks[i - 1], "*") || is_punct_tok(&toks[i - 1], "(") ||
                         is_qualifier_word(&toks[i - 1]))) {
        i--;
    }
    d->start = i;
    d->stars_end = d->name;
    for (size_t k = i; k < d->name; k++) {           // int *(*p)[..]: up to the (
        if (is_punct_tok(&toks[k], "(")) {
            d->stars_end = k;
            break;
        }
    }
    size_t j = d->name + 1;
    while (j < end && is_punct_tok(&toks[j], ")")) j++;
    d->groups = j;
    int sized = 0;
    while (j < end && is_punct_tok(&toks[j], "[")) {
        if (slice_mark_at(toks, j)) {
            d->slices++;
            j += 3;
        } else {
            if (d->slices) d->bad = 1;
            sized = 1;
            j = match_bracket(toks, j) + 1;
        }
    }
    (void)sized;
}

static void slice_params(walker_t *w, size_t open, char *done);

// Its element type's C text: the declaration's type (no static, typedef
// ...) and the declarator's own * (const char *names[..]: const char *).
static char *element_text(walker_t *w, size_t sfirst, size_t send, const declarator_t *d) {
    const token_t *toks = w->f->tokens.items;
    strbuf_t b = {0};
    for (size_t i = sfirst; i < send; i++) {
        if (!is_storage_word(&toks[i])) add_token_text(w->f, i, &b);
    }
    for (size_t i = d->start; i < d->stars_end; i++) add_token_text(w->f, i, &b);
    if (!b.data) strbuf_add(&b, "", 0);
    return b.data;
}

// A declaration toks[first .. end-1] (without its ;). alone: it can't be
// split into two (a for's first part). Its [..] tokens are marked done.
static void slice_decl(walker_t *w, size_t first, size_t end, int alone, char *done) {
    cl_file_t *f = w->f;
    const token_t *toks = f->tokens.items;
    if (first >= end) return;

    // the declarators, split at , (not inside brackets)
    declarator_t ds[64];
    size_t n = 0, part = first;
    for (size_t i = first; i <= end && n < 64; i++) {
        if (i < end && toks[i].kind == TOK_PUNCT &&
            (tok_is(&toks[i], "(") || tok_is(&toks[i], "[") || tok_is(&toks[i], "{"))) {
            i = match_bracket(toks, i);
            continue;
        }
        if (i == end || is_punct_tok(&toks[i], ",")) {
            read_declarator(toks, part, i, &ds[n++]);
            part = i + 1;
        }
    }
    // struct bodies (struct bag { ... } b;  or no name after it): their
    // fields
    for (size_t i = first; i < end; i++) {
        if (is_punct_tok(&toks[i], "=")) break;            // a value from here
        if (toks[i].kind == TOK_PUNCT && (tok_is(&toks[i], "(") || tok_is(&toks[i], "["))) {
            i = match_bracket(toks, i);
            continue;
        }
        if (is_punct_tok(&toks[i], "{")) {
            size_t close = match_bracket(toks, i), fpart = i + 1;
            for (size_t k = i + 1; k <= close; k++) {
                if (k < close && toks[k].kind == TOK_PUNCT &&
                    (tok_is(&toks[k], "(") || tok_is(&toks[k], "[") || tok_is(&toks[k], "{"))) {
                    k = match_bracket(toks, k);
                    continue;
                }
                if (k == close || is_punct_tok(&toks[k], ";")) {
                    slice_decl(w, fpart, k, 0, done);
                    fpart = k + 1;
                }
            }
            i = close;
        }
    }
    if (n == 0 || ds[0].name == NO_TOKEN) return;
    size_t sfirst = first, send = ds[0].start;      // the type: static int
    int slices = 0, plain = 0;
    for (size_t k = 0; k < n; k++) {
        if (ds[k].name == NO_TOKEN) continue;
        if (is_punct_tok(&toks[ds[k].groups], "(")) {       // a function: f(int s[..])
            slice_params(w, ds[k].groups, done);
            plain++;
            continue;
        }
        if (ds[k].slices) slices++;
        else plain++;
    }
    if (!slices) return;

    // each slice declarator: its type's name (slice__int, slice__slice__int)
    const char *names[64] = {0};
    char *elem0 = NULL;
    for (size_t k = 0; k < n; k++) {
        declarator_t *d = &ds[k];
        if (!d->slices) continue;
        for (size_t j = d->groups; j < d->end; j++) {
            if (slice_mark_at(toks, j)) {
                done[j] = done[j + 1] = done[j + 2] = 1;
                j += 2;
            }
        }
        if (d->bad) {
            fail(w, d->name, "a slice of arrays (int a[..][3]) is not supported yet");
            return;
        }
        char *elem = element_text(w, sfirst, send, d);
        if (w->in_generic) {
            if (d->slices > 1 || n > 1) {
                fail(w, d->name, d->slices > 1
                     ? "a slice of slices inside a generic is not supported yet"
                     : "inside a generic, declare each slice on its own");
                free(elem);
                return;
            }
            elem0 = elem;
            break;
        }
        const char *name = NULL;
        for (int s = 0; s < d->slices; s++) {
            name = slice_name_for(w, elem);
            free(elem);
            elem = copy_str(name);
        }
        free(elem);
        names[k] = name;
    }

    // the type's own tokens (not static, typedef ...)
    size_t tfirst = NO_TOKEN, tlast = NO_TOKEN;
    for (size_t i = sfirst; i < send; i++) {
        if (is_storage_word(&toks[i])) continue;
        if (tfirst == NO_TOKEN) tfirst = i;
        tlast = i;
    }
    if (tfirst == NO_TOKEN) {
        fail(w, ds[0].name, "expected a type before the name");
        free(elem0);
        return;
    }
    // what each declarator drops: its element's * and its [..]
    for (size_t k = 0; k < n; k++) {
        declarator_t *d = &ds[k];
        if (!d->slices) continue;
        for (size_t i = d->start; i < d->stars_end; i++) slice_set(f, i, "");
        for (size_t j = d->groups; j < d->end; j++) {
            if (slice_mark_at(toks, j)) {
                slice_set(f, j, CL_GONE);
                slice_set(f, j + 1, CL_GONE);
                slice_set(f, j + 2, CL_GONE);
                j += 2;
            }
        }
    }
    if (w->in_generic) {                             // T s[..]
        slice_type_tokens(w, tfirst, tlast, elem0);
        free(elem0);
        return;
    }
    int same = !plain;
    for (size_t k = 1; k < n && same; k++) same = strcmp(names[k], names[0]) == 0;
    if (same) {                                      // int a[..], b[..]
        for (size_t i = tfirst; i < tlast; i++) {
            if (!is_storage_word(&toks[i])) slice_set(f, i, "");
        }
        slice_set(f, tlast, names[0]);
        return;
    }

    // int a[..], b;  ->  slice__int a; int b;
    char msg[160];
    if (alone) {
        fail(w, ds[0].name, "declare the slice before the for: here C allows "
             "one declaration only");
        return;
    }
    for (size_t i = sfirst; i < send; i++) {
        if (is_punct_tok(&toks[i], "{")) {
            snprintf(msg, sizeof msg, "write the struct on its own: its "
                     "declaration has slices and other names");
            fail(w, ds[0].name, msg);
            return;
        }
    }
    strbuf_t storage = {0}, full = {0};
    for (size_t i = sfirst; i < send; i++) {
        add_token_text(f, i, &full);
        if (is_storage_word(&toks[i])) add_token_text(f, i, &storage);
    }
    if (names[0]) {
        for (size_t i = tfirst; i < tlast; i++) {
            if (!is_storage_word(&toks[i])) slice_set(f, i, "");
        }
        slice_set(f, tlast, names[0]);
    }
    for (size_t k = 1; k < n; k++) {
        strbuf_t b = {0};
        strbuf_add_str(&b, "; ");
        if (names[k]) {
            if (storage.data) {
                strbuf_add_str(&b, storage.data);
                strbuf_add_str(&b, " ");
            }
            strbuf_add_str(&b, names[k]);
        } else {
            strbuf_add_str(&b, full.data);
        }
        slice_set(f, ds[k].first - 1, b.data);       // the , before it
        strbuf_free(&b);
    }
    strbuf_free(&storage);
    strbuf_free(&full);
}

// The parameters in the ( ) at open: each one a declaration.
static void slice_params(walker_t *w, size_t open, char *done) {
    const token_t *toks = w->f->tokens.items;
    size_t close = match_bracket(toks, open), part = open + 1;
    for (size_t i = open + 1; i <= close; i++) {
        if (i < close && toks[i].kind == TOK_PUNCT &&
            (tok_is(&toks[i], "(") || tok_is(&toks[i], "[") || tok_is(&toks[i], "{"))) {
            i = match_bracket(toks, i);
            continue;
        }
        if (i == close || is_punct_tok(&toks[i], ",")) {
            slice_decl(w, part, i, 1, done);
            part = i + 1;
        }
    }
}

// The declarations in n (and below it).
static void slice_decls(walker_t *w, const node_t *n, char *done) {
    const token_t *toks = w->f->tokens.items;
    switch (n->kind) {
    case NODE_DECL: {
        size_t end = is_punct_tok(&toks[n->last], ";") ? n->last : n->last + 1;
        slice_decl(w, n->first, end, 0, done);
        return;
    }
    case NODE_FUNC:
        if (n->name != NO_TOKEN && is_punct_tok(&toks[n->name + 1], "(")) {
            slice_params(w, n->name + 1, done);
        }
        break;
    case NODE_FOR:
        if (n->kid_count && n->kids[0]->kind == NODE_DECL) {   // for (int i = 0; ...)
            const node_t *d = n->kids[0];
            size_t end = is_punct_tok(&toks[d->last], ";") ? d->last : d->last + 1;
            slice_decl(w, d->first, end, 1, done);
            for (size_t i = 1; i < n->kid_count; i++) slice_decls(w, n->kids[i], done);
            return;
        }
        break;
    default:
        break;
    }
    for (size_t i = 0; i < n->kid_count; i++) slice_decls(w, n->kids[i], done);
}

// Keeps what an earlier step put before token i's own text: "static "
// (static { }), "typedef struct p p; " (tag_typedefs).
static char *keep_lead(const cl_file_t *f, size_t i, const char *text) {
    const char *r = f->replace ? f->replace[i] : NULL;
    const token_t *t = &f->tokens.items[i];
    strbuf_t b = {0};
    if (r) {
        size_t rl = strlen(r);
        if (rl > t->len && memcmp(r + rl - t->len, t->start, t->len) == 0 &&
            (r[rl - t->len - 1] == ' ' || r[rl - t->len - 1] == ';')) {
            strbuf_add(&b, r, rl - t->len);
        }
    }
    strbuf_add_str(&b, text);
    if (!b.data) strbuf_add(&b, "", 0);
    return b.data;
}

void slice_names(cl_file_t *f) {
    for (size_t k = 0; k < f->slice_use_count; k++) {
        const slice_use_t *u = &f->slice_uses[k];
        char *text = keep_lead(f, u->tok, u->text);
        free(f->replace[u->tok]);
        f->replace[u->tok] = text;
    }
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
    size_t *marks = NULL, mark_count = 0, mark_cap = 0;     // the [..]
    for (size_t k = 0; k < f->tree->kid_count && !w.failed; k++) {
        const node_t *item = f->tree->kids[k];
        w.item = k;
        w.in_generic = item->kind == NODE_GENERIC_DEF;
        size_t i = item->first;
        if (w.in_generic && !item->module_generic) {
            i = match_bracket(toks, i) + 1;                 // after [K, V]
        }
        while (i <= item->last) {
            // #generic module: a plain List here is [Type]List
            if (item->module_generic && toks[i].kind == TOK_NAME &&
                !(i > 0 && toks[i - 1].kind == TOK_PUNCT &&
                  (tok_is(&toks[i - 1], "]") || tok_is(&toks[i - 1], ".") ||
                   tok_is(&toks[i - 1], "->"))) &&
                !(toks[i + 1].kind == TOK_PUNCT && tok_is(&toks[i + 1], "{"))) {
                const cl_file_t *owner = NULL;
                const node_t *def = generic_in(f, &toks[i], 1, &owner);
                if (def && def->module_generic) {
                    char *types[16];
                    size_t n = def->name_count < 16 ? def->name_count : 16;
                    for (size_t k = 0; k < n; k++) {
                        const token_t *tn = &owner->tokens.items[def->names[k]];
                        types[k] = malloc(tn->len + 1);
                        memcpy(types[k], tn->start, tn->len);
                        types[k][tn->len] = '\0';
                    }
                    generic_inner_use(f, item, i, i, 1, owner, def, types, n);
                    for (size_t k = 0; k < n; k++) free(types[k]);
                }
            }
            if (slice_mark_at(toks, i)) {                // [..]: after this loop
                if (mark_count == mark_cap) {
                    mark_cap = mark_cap ? mark_cap * 2 : 16;
                    marks = realloc(marks, mark_cap * sizeof *marks);
                    if (!marks) {
                        fprintf(stderr, "clc: out of memory\n");
                        exit(1);
                    }
                }
                marks[mark_count++] = i;
                i += 3;
                continue;
            }
            if (toks[i].kind == TOK_PUNCT && tok_is(&toks[i], "[")) {
                size_t close = match_bracket(toks, i);
                const cl_file_t *owner = NULL;
                const node_t *def = toks[close + 1].kind == TOK_NAME
                    ? generic_lookup(f, close + 1, 1, &owner) : NULL;
                if (def) {
                    i = struct_use(&w, i, close, owner, def);
                    continue;
                }
            }
            i++;
        }
    }

    // Slices: first in declarations (int a[..], b;  each name's own [..]),
    // then the ones with no name: (int[..])x, int[..] f()
    char *done = calloc(f->tokens.count + 3, 1);
    if (!done) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    for (size_t k = 0; k < f->tree->kid_count && !w.failed; k++) {
        const node_t *item = f->tree->kids[k];
        w.item = k;
        w.in_generic = item->kind == NODE_GENERIC_DEF;
        slice_decls(&w, item, done);
    }
    size_t m = 0;
    for (size_t k = 0; k < f->tree->kid_count && !w.failed; k++) {
        const node_t *item = f->tree->kids[k];
        w.item = k;
        w.in_generic = item->kind == NODE_GENERIC_DEF;
        size_t start = item->first;
        if (w.in_generic && !item->module_generic) start = match_bracket(toks, start) + 1;
        for (; m < mark_count && marks[m] <= item->last && !w.failed; m++) {
            if (!done[marks[m]]) slice_use(&w, marks[m], start);
        }
    }
    free(done);
    free(marks);
    return !w.failed;
}

// ------------------------------------------------------------------
// Generics inside generics
// ------------------------------------------------------------------

void generic_inner_use(cl_file_t *f, const node_t *outer, size_t first,
                       size_t last, int name_on_first, const cl_file_t *owner,
                       const node_t *target, char *const *types, size_t count) {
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
    for (size_t i = 0; i < count; i++) u.types[i] = copy_str(types[i]);
    f->inner[f->inner_count++] = u;
}

void generic_inner_suffix(cl_file_t *f, const char *suffix) {
    if (f->inner_count) f->inner[f->inner_count - 1].suffix = copy_str(suffix);
}

// "T *" with T = int -> "int *": each name that is one of def's type
// names becomes that version's type ("T (*)(T, T)" too).
static char *substitute(const cl_file_t *f, const instance_t *v, const char *text) {
    strbuf_t b = {0};
    const char *c = text;
    while (*c) {
        if (!is_word_char(*c)) {
            strbuf_add(&b, c, 1);
            c++;
            continue;
        }
        size_t n = 0;
        while (is_word_char(c[n])) n++;
        const char *with = NULL;
        for (size_t k = 0; k < v->def->name_count; k++) {
            const token_t *p = &f->tokens.items[v->def->names[k]];
            if (p->len == n && memcmp(p->start, c, n) == 0) with = v->types[k];
        }
        if (with) strbuf_add_str(&b, with);
        else strbuf_add(&b, c, n);
        c += n;
    }
    if (!b.data) strbuf_add(&b, "", 0);
    return b.data;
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

int generic_expand(cl_file_t *f) {
    size_t steps = 0;
    for (size_t i = 0; i < f->instance_count;) {
        if (++steps > 100000) break;                 // a cycle: stop
        if (f->instances[i].expanded) {
            i++;
            continue;
        }
        int again = 0;                               // something moved before i
        const cl_file_t *o = f->instances[i].owner;  // the generic's file
        for (size_t u = 0; u < o->inner_count && !again; u++) {
            const inner_use_t *use = &o->inner[u];
            if (use->outer != f->instances[i].def) continue;

            char *types[16];
            size_t n = use->type_count < 16 ? use->type_count : 16;
            for (size_t k = 0; k < n; k++) {
                types[k] = substitute(o, &f->instances[i], use->types[k]);
            }
            size_t item = f->instances[i].first_item;
            char *outer_name = copy_str(f->instances[i].name);
            int is_struct = use->target->kids[0]->kind != NODE_FUNC;

            // the name it gets (made if new; added at the end)
            const char *got = generic_version(f, use->target_owner, use->target,
                                              types, item);
            char *name = copy_str(got);
            for (size_t k = 0; k < n; k++) free(types[k]);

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
            f->instances[i].expanded = 1;
            i++;
        }
        // else: look at place i again (the moved struct is there now)
    }
    return 1;
}
