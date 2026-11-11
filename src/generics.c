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

// elem[..] with the [ at `open`: the slice version (or, in a generic, its
// use per version), its tokens recorded for slice_names.
static void slice_use(walker_t *w, size_t open, size_t min) {
    cl_file_t *f = w->f;
    const token_t *toks = f->tokens.items;
    size_t first = slice_elem_start(toks, open, min);
    if (first == open) {
        fail(w, open, "expected a type before [..], like int[..]");
        return;
    }
    const node_t *def = slice_generic("slice");
    const node_t *item = f->tree->kids[w->item];

    // the element type's C text; a [..] inside it: that slice's name
    strbuf_t b = {0};
    for (size_t i = first; i < open; i++) {
        if (toks[i].kind == TOK_PUNCT && tok_is(&toks[i], "[")) {
            if (w->in_generic) {
                fail(w, i, w->in_generic && tok_is(&toks[i + 1], "..")
                     ? "a slice of slices inside a generic is not supported yet"
                     : "a slice of a generic struct inside a generic is not "
                       "supported yet");
                strbuf_free(&b);
                return;
            }
            if (tok_is(&toks[i + 1], "..")) {
                char *inner[1] = {b.data ? b.data : ""};
                const char *name = generic_version(f, cl_slices, def, inner, w->item);
                strbuf_free(&b);
                strbuf_add_str(&b, name);
                i += 2;
                continue;
            }
        }
        add_token_text(f, i, &b);
    }
    char *types[1] = {b.data};
    if (w->in_generic) {
        // T[..] in a generic: slice__int in its int version
        generic_inner_use(f, item, first, open + 2, 0, cl_slices, def, types, 1);
        strbuf_free(&b);
        return;
    }
    const char *name = generic_version(f, cl_slices, def, types, w->item);
    strbuf_free(&b);
    if (f->slice_use_count == f->slice_use_cap) {
        f->slice_use_cap = f->slice_use_cap ? f->slice_use_cap * 2 : 8;
        slice_use_t *l = realloc(f->slice_uses, f->slice_use_cap * sizeof *l);
        if (!l) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        f->slice_uses = l;
    }
    f->slice_uses[f->slice_use_count++] = (slice_use_t){first, open + 2, copy_str(name)};
}

void slice_names(cl_file_t *f) {
    for (size_t k = 0; k < f->slice_use_count; k++) {
        const slice_use_t *u = &f->slice_uses[k];
        // the name on the ]: spaces after an emptied token are dropped
        for (size_t i = u->first; i < u->last; i++) set_token(f, i, "");
        set_token(f, u->last, u->name);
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
    for (size_t k = 0; k < f->tree->kid_count && !w.failed; k++) {
        const node_t *item = f->tree->kids[k];
        w.item = k;
        w.in_generic = item->kind == NODE_GENERIC_DEF;
        size_t i = item->first;
        if (w.in_generic && !item->module_generic) {
            i = match_bracket(toks, i) + 1;                 // after [K, V]
        }
        size_t start = i;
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
            if (toks[i].kind == TOK_PUNCT && tok_is(&toks[i], "[") &&
                toks[i + 1].kind == TOK_PUNCT && tok_is(&toks[i + 1], "..") &&
                toks[i + 2].kind == TOK_PUNCT && tok_is(&toks[i + 2], "]")) {
                slice_use(&w, i, start);                       // int[..]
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
