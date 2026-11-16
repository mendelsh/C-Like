#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>

#line 1 "src/generics.c-l"
#include "generics.h"
#line 3 "src/generics.c-l"
#include <stdio.h>
#line 4 "src/generics.c-l"
#include <stdlib.h>
#line 5 "src/generics.c-l"
#include <string.h>
#line 7 "src/generics.c-l"
#include "parser.h"
#line 8 "src/generics.c-l"
#include "module.h"
#line 9 "src/generics.c-l"
#include "typeinfo.h"
#line 10 "src/generics.c-l"
#include "derive.h"
#line 11 "src/generics.c-l"
#include "types.h"

#line 257 "src/generics.c-l"
typedef struct {
    cl_file_t *f;
    size_t item;          // index of the top-level item being walked
    int in_generic;       // inside a generic's body
    int failed;
    size_t *locals;       // parameters and local variables in scope (their
    size_t local_count;   // name tokens): they hide a generic's name
    size_t local_cap;
    int in_function;
} walker_t;
#line 973 "src/generics.c-l"
typedef struct {
    cl_file_t *f;                // the file that gets the versions
    const cl_file_t *o;          // the generic's file
    const node_t *def;           // the generic, and this version's types
    const type_t *const *args;
    size_t item;
    const char *before;          // this version's name
    int moved;
} expand_t;
#line 13 "src/generics.c-l"
static int same_text(const token_t *a, const token_t *b);
#line 17 "src/generics.c-l"
static void error_at(const cl_file_t *f, size_t i, const char *msg);
#line 23 "src/generics.c-l"
static char *copy_str(const char *s);
#line 30 "src/generics.c-l"
int generic_is_typedef(const cl_file_t *f, const node_t *def);
#line 36 "src/generics.c-l"
size_t generic_name_token(const cl_file_t *f, const node_t *def);
#line 51 "src/generics.c-l"
static const node_t *find_generic_kind(const cl_file_t *f, const token_t *t,
                                       int want_struct);
#line 63 "src/generics.c-l"
const node_t *generic_in(const cl_file_t *g, const token_t *t, int want_struct,
                         const cl_file_t **owner);
#line 75 "src/generics.c-l"
const node_t *generic_lookup(const cl_file_t *f, size_t tok, int want_struct,
                             const cl_file_t **owner);
#line 110 "src/generics.c-l"
static void add_mangled(strbuf_t *b, const char *type);
#line 123 "src/generics.c-l"
static int is_word_char(char c);
#line 128 "src/generics.c-l"
void type_text_add(strbuf_t *b, const char *s, size_t n);
#line 143 "src/generics.c-l"
static char *spaced_type(const char *text);
#line 169 "src/generics.c-l"
static const char *fn_star(const char *text);
#line 173 "src/generics.c-l"
static void add_mangled(strbuf_t *b, const char *type);
#line 177 "src/generics.c-l"
static void add_fn_mangled(strbuf_t *b, const char *text);
#line 228 "src/generics.c-l"
static char *type_word(const char *text);
#line 240 "src/generics.c-l"
const char *generic_version(cl_file_t *f, const cl_file_t *owner,
                            const node_t *def, const type_t *const *args,
                            size_t item);
#line 244 "src/generics.c-l"
static void add_version(cl_file_t *f, instance_t v);
#line 268 "src/generics.c-l"
static void add_local(walker_t *w, size_t tok);
#line 280 "src/generics.c-l"
static int is_local(const walker_t *w, size_t tok);
#line 288 "src/generics.c-l"
static void fail(walker_t *w, size_t tok, const char *msg);
#line 293 "src/generics.c-l"
static void check_types(walker_t *w, const type_t *t, size_t at);
#line 294 "src/generics.c-l"
static void check_name(walker_t *w, const ty_name_t *n, size_t at);
#line 295 "src/generics.c-l"
static void tree_versions(cl_file_t *f, const type_t *t, size_t item);
#line 297 "src/generics.c-l"
int generic_count_ok(const node_t *def, size_t n);
#line 304 "src/generics.c-l"
static int fill_defaults(const cl_file_t *owner, const node_t *def,
                         const type_t **types);
#line 322 "src/generics.c-l"
int generic_defaults(const cl_file_t *owner, const node_t *def,
                     const type_t **types, size_t given);
#line 328 "src/generics.c-l"
int generic_place_args(const cl_file_t *f, type_t *const *args, const size_t *names,
                       size_t count, const cl_file_t *owner, const node_t *def,
                       const type_t **types, strbuf_t *why);
#line 391 "src/generics.c-l"
int generic_instance_args(const cl_file_t *f, const node_t *inst,
                          const cl_file_t *owner, const node_t *def,
                          const type_t **types, strbuf_t *why);
#line 416 "src/generics.c-l"
char *generic_version_name(const cl_file_t *owner, const node_t *def,
                           char *const *types);
#line 435 "src/generics.c-l"
char *generic_version_name_of(const cl_file_t *owner, const node_t *def,
                              const type_t *const *args);
#line 451 "src/generics.c-l"
static void tree_versions(cl_file_t *f, const type_t *t, size_t item);
#line 470 "src/generics.c-l"
const char *generic_version(cl_file_t *f, const cl_file_t *owner,
                            const node_t *def, const type_t *const *args,
                            size_t item);
#line 503 "src/generics.c-l"
const node_t *slice_generic(const char *name);
#line 516 "src/generics.c-l"
char *slice_version_name(const char *elem);
#line 529 "src/generics.c-l"
static void version_use(walker_t *w, node_t *n);
#line 561 "src/generics.c-l"
static void check_types(walker_t *w, const type_t *t, size_t at);
#line 597 "src/generics.c-l"
static void check_name(walker_t *w, const ty_name_t *n, size_t at);
#line 633 "src/generics.c-l"
static int decl_use(walker_t *w, node_t *host, size_t first, size_t end);
#line 696 "src/generics.c-l"
static void visit(walker_t *w, node_t *n);
#line 792 "src/generics.c-l"
int generic_versions(cl_file_t *f);
#line 808 "src/generics.c-l"
void generic_inner_use(cl_file_t *f, const node_t *outer, size_t tok,
                       const cl_file_t *owner, const node_t *target,
                       const type_t *const *types, size_t count,
                       const char *open);
#line 832 "src/generics.c-l"
void generic_inner_recv(cl_file_t *f, const node_t *outer, const node_t *call,
                        const type_t *xt);
#line 847 "src/generics.c-l"
void generic_inner_lead(cl_file_t *f, const char *lead);
#line 851 "src/generics.c-l"
char *generic_text(const char *text, const type_t *const *types, size_t count);
#line 869 "src/generics.c-l"
void generic_inner_text(cl_file_t *f, const node_t *outer, size_t tok, int after,
                        const char *text, const type_t *const *types,
                        size_t count);
#line 891 "src/generics.c-l"
static int version_index(const cl_file_t *f, const char *name);
#line 899 "src/generics.c-l"
static void map_token(instance_t *v, size_t tok, const char *text);
#line 924 "src/generics.c-l"
static void move_version(cl_file_t *f, size_t from, size_t to);
#line 932 "src/generics.c-l"
static void put_before(cl_file_t *f, const char *name, const char *before,
                       int *moved);
#line 943 "src/generics.c-l"
static void need_tree(cl_file_t *f, const type_t *t, size_t item,
                      const char *before, int *moved);
#line 983 "src/generics.c-l"
static const type_t *with_types(const expand_t *x, const type_t *t);
#line 987 "src/generics.c-l"
static void expand_decl(expand_t *x, size_t first, size_t end);
#line 1002 "src/generics.c-l"
static void expand_node(expand_t *x, const node_t *n);
#line 1029 "src/generics.c-l"
static void add_token_so_far(const cl_file_t *o, const instance_t *v, size_t tok,
                             strbuf_t *b);
#line 1043 "src/generics.c-l"
static const char *function_arg(cl_file_t *f, size_t item, const type_t *t);
#line 1083 "src/generics.c-l"
static int function_names(cl_file_t *f, size_t vi, const node_t *n);
#line 1118 "src/generics.c-l"
static int receivers_on_t(cl_file_t *f, size_t i);
#line 1187 "src/generics.c-l"
static int derived_calls(cl_file_t *f, size_t i, const node_t *n);
#line 1218 "src/generics.c-l"
int generic_expand(cl_file_t *f);
#line 13 "src/generics.c-l"
static int same_text(const token_t *a, const token_t *b) {
    return a->len == b->len && memcmp(a->start, b->start, a->len) == 0;
}
#line 17 "src/generics.c-l"
static void error_at(const cl_file_t *f, size_t i, const char *msg) {
    const token_t *t = &f->tokens.items[i];
    fprintf(stderr, "%s:%u:%u: error: %s\n", f->path, t->line, t->col, msg);
    macro_note(f->path, t);
}
#line 23 "src/generics.c-l"
static char *copy_str(const char *s) {
    strbuf_t b = {0};
    strbuf_add_str(&b, s);
    if (!b.data) strbuf_add(&b, "", 0);
    return b.data;
}
#line 30 "src/generics.c-l"
int generic_is_typedef(const cl_file_t *f, const node_t *def) {
    const node_t *item = def->kids[0];
    return item->kind == NODE_DECL && item->name_count == 1 &&
           tok_is(&f->tokens.items[item->first], "typedef");
}
#line 36 "src/generics.c-l"
size_t generic_name_token(const cl_file_t *f, const node_t *def) {
    const node_t *item = def->kids[0];
    if (item->kind == NODE_FUNC) return item->name;
    if (generic_is_typedef(f, def)) return item->names[0];   // typedef ... name;
    const token_t *toks = f->tokens.items;
    for (size_t i = item->first; i < item->last; i++) {   // struct record {
        if (toks[i].kind == TOK_NAME &&
            (tok_is(&toks[i], "struct") || tok_is(&toks[i], "union"))) {
            return i + 1;
        }
    }
    return NO_TOKEN;
}
#line 50 "src/generics.c-l"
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
#line 63 "src/generics.c-l"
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
#line 75 "src/generics.c-l"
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
#line 108 "src/generics.c-l"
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
#line 123 "src/generics.c-l"
static int is_word_char(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_';
}
#line 128 "src/generics.c-l"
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
#line 141 "src/generics.c-l"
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
#line 167 "src/generics.c-l"
// In a type's text with clc's spaces: where "(*)" is (a function
// pointer: "void (*)(int)"), or NULL.
static const char *fn_star(const char *text) {
    return strstr(text, "(*)");
}
#line 175 "src/generics.c-l"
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
#line 226 "src/generics.c-l"
// A version's type as a word for its name: a function pointer type is
// fn__void_of_int, else the text itself. New memory.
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
#line 244 "src/generics.c-l"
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
#line 268 "src/generics.c-l"
static void add_local(walker_t *w, size_t tok) {
    if (w->local_count == w->local_cap) {
        w->local_cap = w->local_cap ? w->local_cap * 2 : 16;
        w->locals = realloc(w->locals, w->local_cap * sizeof *w->locals);
        if (!w->locals) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
    }
    w->locals[w->local_count++] = tok;
}
#line 280 "src/generics.c-l"
static int is_local(const walker_t *w, size_t tok) {
    const token_t *t = &w->f->tokens.items[tok];
    for (size_t i = w->local_count; i > 0; i--) {
        if (same_text(&w->f->tokens.items[w->locals[i - 1]], t)) return 1;
    }
    return 0;
}
#line 288 "src/generics.c-l"
static void fail(walker_t *w, size_t tok, const char *msg) {
    if (!w->failed) error_at(w->f, tok, msg);
    w->failed = 1;
}
#line 297 "src/generics.c-l"
int generic_count_ok(const node_t *def, size_t n) {
    if (n == def->name_count) return 1;
    if (n > def->name_count || !def->type_default) return 0;
    return def->type_default[n] != NO_TOKEN;     // the rest have one too
}
#line 303 "src/generics.c-l"
// The empty places in types[] (NULL) from their defaults, in order.
static int fill_defaults(const cl_file_t *owner, const node_t *def,
                         const type_t **types) {
    if (def->name_count > MAX_TYPE_PARAMS) return 0;
    for (size_t k = 0; k < def->name_count; k++) {
        if (types[k]) continue;
        if (!def->type_default || def->type_default[k] == NO_TOKEN) return 0;
        size_t first = def->type_default[k], end = def->type_default_end[k];
        type_t *t = ty_value_start(&owner->tokens.items[first])
                    ? ty_value(owner, first, end)        // shrink = 0
                    : ty_read_type(owner, def, first, end);
        if (!t) return 0;
        type_resolve(t);
        const type_t *s = type_substitute(owner, def, types, t);
        types[k] = s ? s : t;
    }
    return 1;
}
#line 322 "src/generics.c-l"
int generic_defaults(const cl_file_t *owner, const node_t *def,
                     const type_t **types, size_t given) {
    for (size_t k = given; k < def->name_count && k < MAX_TYPE_PARAMS; k++) types[k] = NULL;
    return fill_defaults(owner, def, types);
}
#line 328 "src/generics.c-l"
int generic_place_args(const cl_file_t *f, type_t *const *args, const size_t *names,
                       size_t count, const cl_file_t *owner, const node_t *def,
                       const type_t **types, strbuf_t *why) {
    strbuf_t dummy = {0};
    if (!why) why = &dummy;
    int ok = 0;
    if (def->name_count > MAX_TYPE_PARAMS) goto done;
    for (size_t k = 0; k < def->name_count; k++) types[k] = NULL;
    size_t pos = 0;
    int named = 0;
    for (size_t i = 0; i < count; i++) {
        size_t k = pos;
        if (names && names[i] != NO_TOKEN) {     // shrink = 4
            const token_t *n = &f->tokens.items[names[i]];
            named = 1;
            for (k = 0; k < def->name_count; k++) {
                if (same_text(&owner->tokens.items[def->names[k]], n)) break;
            }
            if (k == def->name_count) {
                strbuf_add_str(why, "it has no type name ");
                strbuf_add(why, n->start, n->len);
                goto done;
            }
        } else if (named) {
            strbuf_add_str(why, "a type without a name can't come after one "
                           "with a name");
            goto done;
        } else {
            pos++;
        }
        if (k >= def->name_count) {
            char msg[64];
            snprintf(msg, sizeof msg, "takes %zu type%s in [ ], not %zu",
                     def->name_count, def->name_count == 1 ? "" : "s", count);
            strbuf_add_str(why, msg);
            goto done;
        }
        if (types[k]) {
            const token_t *n = &owner->tokens.items[def->names[k]];
            strbuf_add(why, n->start, n->len);
            strbuf_add_str(why, " is given twice");
            goto done;
        }
        types[k] = args[i];
    }
    for (size_t k = 0; k < def->name_count; k++) {
        if (types[k] || (def->type_default && def->type_default[k] != NO_TOKEN)) continue;
        const token_t *n = &owner->tokens.items[def->names[k]];
        strbuf_add_str(why, "its type ");
        strbuf_add(why, n->start, n->len);
        strbuf_add_str(why, " is not given (and has no default)");
        goto done;
    }
    if (!fill_defaults(owner, def, types)) {
        strbuf_add_str(why, "clc can't read one of its default types");
        goto done;
    }
    ok = 1;
done:
    strbuf_free(&dummy);
    return ok;
}
#line 391 "src/generics.c-l"
int generic_instance_args(const cl_file_t *f, const node_t *inst,
                          const cl_file_t *owner, const node_t *def,
                          const type_t **types, strbuf_t *why) {
    type_t *args[MAX_TYPE_PARAMS];
    size_t names[MAX_TYPE_PARAMS];
    size_t count = inst->kid_count;
    if (count > MAX_TYPE_PARAMS) return 0;
    const token_t *toks = f->tokens.items;
    for (size_t i = 0; i < count; i++) {
        const node_t *kid = inst->kids[i];
        size_t first = kid->first, end = kid->last + 1;
        names[i] = NO_TOKEN;
        if (end > first + 2 && toks[first].kind == TOK_NAME &&
            toks[first + 1].kind == TOK_PUNCT && tok_is(&toks[first + 1], "=")) {
            names[i] = first;
            first += 2;
        }
        args[i] = ty_value_start(&toks[first])
                  ? ty_value(f, first, end)
                  : (type_t *)type_written(f, first, end);
        if (!args[i]) return 0;
    }
    return generic_place_args(f, args, names, count, owner, def, types, why);
}
#line 416 "src/generics.c-l"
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
#line 435 "src/generics.c-l"
char *generic_version_name_of(const cl_file_t *owner, const node_t *def,
                              const type_t *const *args) {
    char *texts[MAX_TYPE_PARAMS];
    size_t count = def->name_count < MAX_TYPE_PARAMS ? def->name_count : MAX_TYPE_PARAMS;
    for (size_t i = 0; i < count; i++) {
        strbuf_t b = {0};
        type_c_spelling(args[i], &b);
        texts[i] = b.data;
    }
    char *name = generic_version_name(owner, def, texts);
    for (size_t i = 0; i < count; i++) free(texts[i]);
    return name;
}
#line 449 "src/generics.c-l"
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
#line 470 "src/generics.c-l"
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
#line 499 "src/generics.c-l"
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
#line 516 "src/generics.c-l"
char *slice_version_name(const char *elem) {
    const node_t *def = slice_generic("slice");
    char *types[1] = {(char *)elem};
    return generic_version_name(cl_slices, def, types);
}
#line 522 "src/generics.c-l"
// ------------------------------------------------------------------
// The types of a file: its c-like ones are checked, their nodes marked
// (NODE_CLIKE: emit.c writes them from their trees), their versions made
// ------------------------------------------------------------------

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
    const type_t *types[MAX_TYPE_PARAMS];
    strbuf_t why = {0};
    if (!generic_instance_args(f, n, owner, g, types, &why)) {
        const char *wt = why.data ? why.data : "expected types in [ ]";
        snprintf(msg, sizeof msg, "%.*s%s%s", (int)name->len, name->start,
                 strncmp(wt, "takes ", 6) == 0 ? " " : ": ", wt);
        strbuf_free(&why);
        fail(w, n->first, msg);
        return;
    }
    for (size_t i = 0; i < g->name_count && i < MAX_TYPE_PARAMS; i++) {
        check_types(w, types[i], n->first);
    }
    n->flags |= NODE_CLIKE;
    // (inside a generic: made per version, see generic_expand)
    if (!w->in_generic && !w->failed) generic_version(f, owner, g, types, w->item);
}
#line 560 "src/generics.c-l"
// The types in tree t: says what is wrong with them.
static void check_types(walker_t *w, const type_t *t, size_t at) {
    const token_t *toks = w->f->tokens.items;
    char msg[256];
    for (; t && !w->failed; t = t->elem) {
        for (size_t k = 0; k < t->param_count; k++) {
            const ty_name_t *p = &t->params[k];
            check_name(w, p, p->name != NO_TOKEN ? p->name : t->first);
        }
        for (size_t k = 0; k < t->arg_count; k++) check_types(w, t->args[k], at);
        const cl_file_t *fo;
        if (t->kind == TY_GENERIC && !t->def_file && t->file == w->f &&
            !generic_lookup(w->f, t->name, 0, &fo)) {    // [int]hash.eq: fine
            const cl_file_t *owner;
            const node_t *def = generic_lookup(w->f, t->name, 1, &owner);
            const token_t *name = &toks[t->name];
            if (!def) {
                snprintf(msg, sizeof msg, "%.*s is not a generic struct (one "
                         "declared with [T] in front)", (int)name->len, name->start);
                fail(w, t->name, msg);
            } else {
                const type_t *types[MAX_TYPE_PARAMS];
                strbuf_t why = {0};
                if (generic_place_args(t->file, t->args, t->arg_names, t->arg_count,
                                       owner, def, types, &why) || !why.data) {
                    strbuf_add_str(&why, "clc can't read the types in [ ]");
                }
                snprintf(msg, sizeof msg, "%.*s%s%s", (int)name->len, name->start,
                         strncmp(why.data, "takes ", 6) == 0 ? " " : ": ", why.data);
                strbuf_free(&why);
                fail(w, t->open, msg);
            }
        }
    }
}
#line 596 "src/generics.c-l"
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
#line 630 "src/generics.c-l"
// The declaration in tokens first .. end - 1 (in node host: a
// declaration, a function's head, a struct's field). Returns 1 if it has
// c-like types.
static int decl_use(walker_t *w, node_t *host, size_t first, size_t end) {
    cl_file_t *f = w->f;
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
        int any = 0;
        while (!w->failed && ty_next_field(f, &pos, &ff, &fe)) {
            any = 1;
            if (decl_use(w, host, ff, fe)) fields = 1;
            // a field that takes no room (heap *alloc): left out in C
            ty_decl_t fd;
            if (type_read_decl(f, ff, fe, &fd)) {
                for (size_t k = 0; k < fd.count; k++) {
                    if (type_takes_no_room(fd.names[k].type)) fields = 1;
                }
                ty_decl_free(&fd);
            }
        }
        // struct heap {};  (no fields): not written to C
        if (!any && d.count == 0 && d.base->tag == TAG_STRUCT) fields = 1;
    }
    // a variable (or a field) of a type with no fields: nothing to keep
    for (size_t k = 0; k < d.count && !w->failed; k++) {
        const ty_name_t *n = &d.names[k];
        if (n->name != NO_TOKEN && !(d.storage & TS_TYPEDEF) &&
            n->type->kind != TY_FUNC && type_is_empty(n->type)) {
            fail(w, n->name, "a struct with no fields holds nothing (it isn't "
                 "written to C): use it through a pointer (heap *h), not as a value");
        }
    }
    size_t at = d.count && d.names[0].name != NO_TOKEN ? d.names[0].name : first;
    if (clike && !w->failed) {
        // C writes each name of a c-like declaration on its own
        // (int a[..], b;  ->  slice__int a; int b;). Where it can't:
        // (emit.c writes each name as its own declaration; a struct
        // body first, and for that it needs a name)
        if (d.base->body != NO_TOKEN && d.base->tag == TAG_ENUM) {
            fail(w, at, "write the enum on its own: its declaration has "
                 "c-like types (like a slice)");
        } else if (d.base->body != NO_TOKEN && d.base->name == NO_TOKEN) {
            fail(w, at, "give the struct a name: its declaration has c-like "
                 "types (like a slice), so C needs it written on its own");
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
#line 696 "src/generics.c-l"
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
        if (!is_local(w, n->first) && generic_lookup(f, n->first, 0, &owner)) {
            char msg[256];
            snprintf(msg, sizeof msg, "%.*s is generic: write which version, "
                     "like [int]%.*s(...)", (int)t->len, t->start,
                     (int)t->len, t->start);
            fail(w, n->first, msg);
        }
        return;
    }
    case NODE_CALL: {
        if (derive_kind(f, n) && !w->in_generic) {
            fail(w, n->first, "__clc_hash, __clc_eq and __clc_cmp only work "
                 "inside a generic (use std/hash and std/sort)");
            return;
        }
        // max(a, b): types.c works out T from the arguments
        const cl_file_t *owner;
        if (n->kids[0]->kind == NODE_NAME && !is_local(w, n->kids[0]->first) &&
            generic_lookup(f, n->kids[0]->first, 0, &owner)) {
            for (size_t i = 1; i < n->kid_count; i++) visit(w, n->kids[i]);
            return;
        }
        break;
    }
    case NODE_SIZEOF: {
        // sizeof(List) in a #generic module: the parser can't tell List
        // is a type (a struct named without the word struct), so it read
        // a value in ( ). A c-like type there is made a type node.
        node_t *paren = n->kid_count == 1 ? n->kids[0] : NULL;
        if (paren && paren->kind == NODE_PAREN && paren->kid_count == 1 &&
            paren->kids[0]->kind == NODE_NAME) {
            size_t name = paren->kids[0]->first;
            const type_t *t = type_written(f, name, name + 1);
            if (t && ty_is_clike(t)) {
                node_free(paren->kids[0]);
                paren->kid_count = 0;
                paren->kind = NODE_TYPE;
                paren->first = paren->last = name;
            }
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
        for (size_t i = 0; i < n->kid_count; i++) visit(w, n->kids[i]);
        if (w->in_function) {                    // its names, from here on
            for (size_t i = 0; i < n->name_count; i++) add_local(w, n->names[i]);
        }
        return;
    case NODE_FUNC: {                    // its head, up to the body's {
        if (decl_use(w, n, n->first, n->kids[0]->first)) n->flags |= NODE_CLIKE;
        for (size_t i = 0; n->defaults && i < n->param_count; i++) {
            if (n->defaults[i]) visit(w, n->defaults[i]);
        }
        size_t mark = w->local_count;
        for (size_t i = 0; i < n->name_count; i++) add_local(w, n->names[i]);
        w->in_function++;
        for (size_t i = 0; i < n->kid_count; i++) visit(w, n->kids[i]);
        w->in_function--;
        w->local_count = mark;
        return;
    }
    case NODE_BLOCK:
    case NODE_FOR: {                     // their locals end with them
        size_t mark = w->local_count;
        for (size_t i = 0; i < n->kid_count; i++) visit(w, n->kids[i]);
        w->local_count = mark;
        return;
    }
    default:
        break;
    }
    for (size_t i = 0; i < n->kid_count; i++) visit(w, n->kids[i]);
    for (size_t i = 0; n->defaults && i < n->param_count; i++) {
        if (n->defaults[i]) visit(w, n->defaults[i]);
    }
}
#line 792 "src/generics.c-l"
int generic_versions(cl_file_t *f) {
    walker_t w = {f, 0, 0, 0, NULL, 0, 0, 0};
    for (size_t i = 0; i < f->tree->kid_count; i++) {
        node_t *item = f->tree->kids[i];
        w.item = i;
        w.in_generic = item->kind == NODE_GENERIC_DEF;
        visit(&w, item);
    }
    free(w.locals);
    return !w.failed;
}
#line 804 "src/generics.c-l"
// ------------------------------------------------------------------
// Generics inside generics
// ------------------------------------------------------------------

void generic_inner_use(cl_file_t *f, const node_t *outer, size_t tok,
                       const cl_file_t *owner, const node_t *target,
                       const type_t *const *types, size_t count,
                       const char *open) {
    if (f->inner_count == f->inner_cap) {
        f->inner_cap = f->inner_cap ? f->inner_cap * 2 : 8;
        inner_use_t *l = realloc(f->inner, f->inner_cap * sizeof *l);
        if (!l) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        f->inner = l;
    }
    inner_use_t u = {outer, tok, target, owner, NULL, count,
                     open ? copy_str(open) : NULL, NULL};
    u.types = malloc((count ? count : 1) * sizeof *u.types);
    if (!u.types) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    for (size_t i = 0; i < count; i++) u.types[i] = types[i];
    f->inner[f->inner_count++] = u;
}
#line 832 "src/generics.c-l"
void generic_inner_recv(cl_file_t *f, const node_t *outer, const node_t *call,
                        const type_t *xt) {
    if (f->inner_recv_count == f->inner_recv_cap) {
        f->inner_recv_cap = f->inner_recv_cap ? f->inner_recv_cap * 2 : 8;
        inner_recv_t *l = realloc(f->inner_recvs, f->inner_recv_cap * sizeof *l);
        if (!l) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        f->inner_recvs = l;
    }
    inner_recv_t r = {outer, call, xt};
    f->inner_recvs[f->inner_recv_count++] = r;
}
#line 847 "src/generics.c-l"
void generic_inner_lead(cl_file_t *f, const char *lead) {
    if (f->inner_count) f->inner[f->inner_count - 1].lead = copy_str(lead);
}
#line 851 "src/generics.c-l"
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
#line 869 "src/generics.c-l"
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
#line 891 "src/generics.c-l"
static int version_index(const cl_file_t *f, const char *name) {
    for (size_t i = 0; i < f->instance_count; i++) {
        if (strcmp(f->instances[i].name, name) == 0) return (int)i;
    }
    return -1;
}
#line 898 "src/generics.c-l"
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
#line 923 "src/generics.c-l"
// Moves version `from` to place `to` (to < from), keeping the rest in order.
static void move_version(cl_file_t *f, size_t from, size_t to) {
    instance_t v = f->instances[from];
    memmove(&f->instances[to + 1], &f->instances[to], (from - to) * sizeof v);
    f->instances[to] = v;
}
#line 930 "src/generics.c-l"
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
#line 941 "src/generics.c-l"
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
#line 983 "src/generics.c-l"
static const type_t *with_types(const expand_t *x, const type_t *t) {
    return type_substitute(x->o, x->def, x->args, t);
}
#line 987 "src/generics.c-l"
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
#line 1000 "src/generics.c-l"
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
            if (!g || !generic_instance_args(x->o, n, owner, g, types, NULL)) return;
            for (size_t k = 0; k < g->name_count && k < MAX_TYPE_PARAMS; k++) {
                types[k] = with_types(x, types[k]);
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
#line 1027 "src/generics.c-l"
// What token tok is written as in version v's copy so far: an earlier
// rewrite of this version, else the file's, else its own text.
static void add_token_so_far(const cl_file_t *o, const instance_t *v, size_t tok,
                             strbuf_t *b) {
    const token_t *t = &o->tokens.items[tok];
    const char *text = o->replace ? o->replace[tok] : NULL;
    for (size_t k = 0; k < v->map_count; k++) {
        if (v->map_tok[k] == tok) text = v->map_text[k];
    }
    if (text) strbuf_add_str(b, text);
    else strbuf_add(b, t->start, t->len);
}
#line 1040 "src/generics.c-l"
// The C name of a function given in [ ]: [int, h]map gives h, and
// [int, ops.hash]map cl_module_ops_hash. NULL if t is not a plain name
// that is not a type.
static const char *function_arg(cl_file_t *f, size_t item, const type_t *t) {
    const cl_file_t *owner;
    const node_t *g;
    if (t && t->kind == TY_VALUE) {                  // [int, 4]: (4)
        strbuf_t b = {0};
        strbuf_add_str(&b, "(");
        ty_value_text(t, 1, &b);
        strbuf_add_str(&b, ")");
        return b.data;
    }
    if (t && t->kind == TY_GENERIC && !t->def_file && t->file &&
        (g = generic_lookup(t->file, t->name, 0, &owner)) != NULL &&
        generic_count_ok(g, t->arg_count)) {
        // [K]hash.eq: that version of the generic function
        const type_t *types[MAX_TYPE_PARAMS];
        for (size_t k = 0; k < t->arg_count && k < MAX_TYPE_PARAMS; k++) types[k] = t->args[k];
        if (!generic_defaults(owner, g, types, t->arg_count)) return NULL;
        return copy_str(generic_version(f, owner, g, types, item));
    }
    if (!t || t->kind != TY_BASE || t->tag != TAG_NONE || t->elem || !t->file ||
        t->name == NO_TOKEN || t->def_file || t->quals) {
        return NULL;
    }
    const char *r = t->file->replace ? t->file->replace[t->name] : NULL;
    if (r) return copy_str(r);
    const token_t *tok = &t->file->tokens.items[t->name];
    char *s = malloc(tok->len + 1);
    if (!s) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    memcpy(s, tok->start, tok->len);
    s[tok->len] = '\0';
    return s;
}
#line 1079 "src/generics.c-l"
// A type name of the generic used as a value in its body, like Hash in
// Hash(&key): the function given for it in [ ]. Each version writes its
// function there, so [int, h1]map and [int, h2]map are two versions
// that call h1 and h2 (and C can inline them).
static int function_names(cl_file_t *f, size_t vi, const node_t *n) {
    const cl_file_t *o = f->instances[vi].owner;
    const token_t *toks = o->tokens.items;
    int ok = 1;
    if (n->kind == NODE_NAME) {
        const node_t *def = f->instances[vi].def;
        for (size_t k = 0; k < def->name_count && k < f->instances[vi].type_count; k++) {
            const token_t *p = &toks[def->names[k]];
            if (!same_text(&toks[n->first], p)) continue;
            instance_t copy = f->instances[vi];  // (versions may be added)
            const char *c = function_arg(f, copy.first_item, copy.args[k]);
            if (!c) {
                char msg[320];
                strbuf_t got = {0};
                type_text(copy.args[k], &got);
                snprintf(msg, sizeof msg, "%.*s is used as a function here, so "
                         "[ ] must give a function's name for it, not the type %s",
                         (int)p->len, p->start, got.data ? got.data : "?");
                strbuf_free(&got);
                error_at(o, n->first, msg);
                return 0;
            }
            map_token(&f->instances[vi], n->first, c);
            free((char *)c);
        }
    }
    for (size_t i = 0; ok && i < n->kid_count; i++) ok = function_names(f, vi, n->kids[i]);
    for (size_t i = 0; ok && n->defaults && i < n->param_count; i++) {
        if (n->defaults[i]) ok = function_names(f, vi, n->defaults[i]);
    }
    return ok;
}
#line 1116 "src/generics.c-l"
// The receiver calls on a T in version i's generic (inner_recv_t): each
// written as the call of its version's module function.
static int receivers_on_t(cl_file_t *f, size_t i) {
    const instance_t v0 = f->instances[i];
    const cl_file_t *o = v0.owner;
    const token_t *toks = o->tokens.items;
    for (size_t u = 0; u < o->inner_recv_count; u++) {
        const inner_recv_t *r = &o->inner_recvs[u];
        if (r->outer != v0.def) continue;
        const node_t *call = r->call, *callee = call->kids[0], *x = callee->kids[0];
        const token_t *name = &toks[callee->name];
        const type_t *xv = type_substitute(o, v0.def, (const type_t *const *)v0.args, r->xt);
        strbuf_t cname = {0};
        const type_t *pt;
        int gives_back = 0;
        if (!xv || !receiver_target(xv, name, &cname, &pt, &gives_back)) {
            strbuf_t ts = {0};
            type_text(xv, &ts);
            char msg[300];
            snprintf(msg, sizeof msg, "in version %s: %.*s() is not a function of "
                     "the module of %s (a generic one isn't done here)", v0.name,
                     (int)name->len, name->start, ts.data ? ts.data : "?");
            strbuf_free(&ts);
            strbuf_free(&cname);
            error_at(o, callee->name, msg);
            return 0;
        }
        int diff = type_depth(pt) - type_depth(xv);
        if (diff > 1 || diff < -1) {
            char msg[200];
            snprintf(msg, sizeof msg, "in version %s: %.*s() needs another "
                     "number of * than this", v0.name, (int)name->len, name->start);
            strbuf_free(&cname);
            error_at(o, callee->name, msg);
            return 0;
        }
        instance_t *v = &f->instances[i];
        int wrap = diff != 0 && x->kind != NODE_NAME && x->kind != NODE_PAREN;
        strbuf_t first = {0};
        if ((call->flags & NODE_STATEMENT) && gives_back && diff == 0) {
            for (size_t t = x->first; t <= x->last; t++) {    // x = f(x, ...)
                add_token_so_far(o, v, t, &first);
            }
            strbuf_add_str(&first, " = ");
        }
        strbuf_add(&first, cname.data, cname.len);
        strbuf_add_str(&first, "(");
        if (diff == 1) strbuf_add_str(&first, "&");
        if (diff == -1) strbuf_add_str(&first, "*");
        if (wrap) strbuf_add_str(&first, "(");
        add_token_so_far(o, v, x->first, &first);
        if (wrap && x->first == x->last) strbuf_add_str(&first, ")");
        map_token(v, x->first, first.data);
        if (wrap && x->first != x->last) {
            strbuf_t last = {0};
            add_token_so_far(o, v, x->last, &last);
            strbuf_add_str(&last, ")");
            map_token(v, x->last, last.data);
            strbuf_free(&last);
        }
        map_token(v, callee->op, "");                       // .
        map_token(v, callee->name, "");                     // grow
        map_token(v, callee->last + 1, call->kid_count > 1 ? ", " : "");   // (
        strbuf_free(&first);
        strbuf_free(&cname);
    }
    return 1;
}
#line 1185 "src/generics.c-l"
// __clc_hash(x, seed) / __clc_eq(a, b) in generic def's body (node n
// and below): each version gets its own C for them (derive.h).
static int derived_calls(cl_file_t *f, size_t i, const node_t *n) {
    const cl_file_t *o = f->instances[i].owner;
    if (derive_kind(o, n)) {
        instance_t copy = f->instances[i];       // (versions may be added)
        char *args[4] = {NULL, NULL, NULL, NULL};
        for (size_t k = 1; k < n->kid_count && k <= 4; k++) {
            strbuf_t b = {0};
            const node_t *a = n->kids[k];
            for (size_t t = a->first; t <= a->last; t++) {
                if (b.len) strbuf_add_str(&b, " ");
                add_token_so_far(o, &copy, t, &b);
            }
            args[k - 1] = b.data ? b.data : copy_str("");
        }
        strbuf_t text = {0};
        int ok = derive_text(f, &copy, n, args, &text);
        for (size_t k = 0; k < 4; k++) free(args[k]);
        if (ok) {
            instance_t *v = &f->instances[i];
            map_token(v, n->first, text.data);
            for (size_t t = n->first + 1; t <= n->last; t++) map_token(v, t, "");
        }
        strbuf_free(&text);
        return ok;
    }
    for (size_t k = 0; k < n->kid_count; k++) {
        if (!derived_calls(f, i, n->kids[k])) return 0;
    }
    return 1;
}
#line 1218 "src/generics.c-l"
int generic_expand(cl_file_t *f) {
    size_t steps = 0;
    for (size_t i = 0; i < f->instance_count;) {
        if (++steps > 100000) break;                 // a cycle: stop
        if (f->instances[i].expanded) {
            i++;
            continue;
        }
        const cl_file_t *o = f->instances[i].owner;  // the generic's file
        const node_t *def = f->instances[i].def;
        const type_t *const *args = (const type_t *const *)f->instances[i].args;
        size_t item = f->instances[i].first_item;

        // 1. the versions its own types need: [T]pair in its body, T[..]
        //    (a struct comes before what holds it: if one moved before
        //    place i, that one is looked at first)
        char *self = copy_str(f->instances[i].name);
        expand_t x = {f, o, def, args, item, self, 0};
        expand_node(&x, def->kids[0]);
        for (size_t u = 0; u < o->inner_text_count; u++) {   // and its texts'
            const inner_text_t *it = &o->inner_texts[u];
            for (size_t k = 0; k < it->type_count && it->outer == def; k++) {
                need_tree(f, with_types(&x, it->types[k]), item, self, &x.moved);
            }
        }
        free(self);
        if (x.moved) continue;

        // 2. the calls of generics in its body: their versions, and
        //    their names in this copy (in the order they were found: a
        //    later one goes around an earlier one on the same token)
        for (size_t u = 0; u < o->inner_count; u++) {
            const inner_use_t *use = &o->inner[u];
            if (use->outer != def) continue;
            const type_t *types[MAX_TYPE_PARAMS];
            size_t n = use->type_count < MAX_TYPE_PARAMS ? use->type_count
                                                         : MAX_TYPE_PARAMS;
            for (size_t k = 0; k < n; k++) {
                types[k] = type_substitute(o, def, args, use->types[k]);
            }
            const char *name = generic_version(f, use->target_owner, use->target,
                                               types, item);
            instance_t *v = &f->instances[i];
            strbuf_t b = {0};
            if (use->lead) strbuf_add_str(&b, use->lead);   // l = push__int(l
            strbuf_add_str(&b, name);
            if (use->open) {                         // push__int(&x
                strbuf_add_str(&b, use->open);
                add_token_so_far(o, v, use->tok, &b);
            }
            map_token(v, use->tok, b.data);
            strbuf_free(&b);
        }
        // 3. the texts with types in them, with this version's types
        for (size_t u = 0; u < o->inner_text_count; u++) {
            const inner_text_t *it = &o->inner_texts[u];
            instance_t *v = &f->instances[i];
            if (it->outer != def) continue;
            const type_t *types[26];
            size_t n = it->type_count < 26 ? it->type_count : 26;
            for (size_t k = 0; k < n; k++) {
                types[k] = type_substitute(o, def, args, it->types[k]);
            }
            char *text = generic_text(it->text, types, n);
            strbuf_t b = {0};
            if (!it->after) strbuf_add_str(&b, text);
            add_token_so_far(o, v, it->tok, &b);
            if (it->after) strbuf_add_str(&b, text);
            map_token(v, it->tok, b.data);
            strbuf_free(&b);
            free(text);
        }
        // 4. its type names used as functions: Hash(&key) -> h(&key)
        if (!function_names(f, i, def->kids[0])) return 0;
        // 5. a hash or == written by clc: __clc_hash(x, seed)
        if (!derived_calls(f, i, def->kids[0])) return 0;
        // 6. receivers on a T: h.alloc.grow(p) -> cl_module_alloc_grow(h.alloc, p)
        if (!receivers_on_t(f, i)) return 0;
        f->instances[i].expanded = 1;
        i++;
    }
    return 1;
}
