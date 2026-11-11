// Receivers: x.name(args) -> cl_module_<m>_name(x, args) when x's type
// is a type of module m. x can be any expression whose type the
// compiler can work out (see expr_type below).
//
// $ operators work the same way: a $set b -> cl_module_<m>_set(a, b),
// $lsb a -> cl_module_<m>_lsb(a), m from the type of a.

#include "types.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ctypes.h"
#include "generics.h"
#include "module.h"
#include "parser.h"
#include "platform.h"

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

// Token i's module C name (cl_module_...) if module renames gave it one,
// else NULL. (Other rewrites, like [point]pair -> pair__point, are not
// module names.)
static const char *module_c_name(const cl_file_t *f, size_t i) {
    const char *c = f->replace ? f->replace[i] : NULL;
    return c && strncmp(c, "cl_module_", 10) == 0 ? c : NULL;
}

// Is c the C name "cl_module_<module>_<name>"?
static int is_c_name(const char *c, const char *module, const token_t *name) {
    size_t mlen = strlen(module);
    return strncmp(c, "cl_module_", 10) == 0 &&
           strncmp(c + 10, module, mlen) == 0 && c[10 + mlen] == '_' &&
           strlen(c + 11 + mlen) == name->len &&
           memcmp(c + 11 + mlen, name->start, name->len) == 0;
}

// Words before the type that don't change it: static const t *p -> t
static int is_qualifier(const token_t *t) {
    static const char *words[] = {
        "const", "volatile", "restrict", "__restrict", "static", "extern",
        "register", "auto", "inline", "__inline", "_Thread_local",
        "thread_local", "constexpr", "_Noreturn", "__extension__", "typedef",
    };
    for (size_t i = 0; i < sizeof words / sizeof words[0]; i++) {
        if (t->kind == TOK_NAME && tok_is(t, words[i])) return 1;
    }
    return 0;
}

// The type's first token in toks[first .. end-1]: the first name that is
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
        if (is_punct(t, "[")) return i;            // [int]pair: a generic struct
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

// The part of toks[first .. close] holding token `tok`, split at , (and
// ; if semi). Sets *pfirst / *pend. Returns 0 if not found.
static int find_part(const token_t *toks, size_t first, size_t close,
                     size_t tok, int semi, size_t *pfirst, size_t *pend) {
    size_t part = first;
    for (size_t i = first; i <= close; i++) {
        if (i < close && is_open(&toks[i])) {
            i = match(toks, i);
            continue;
        }
        if (i == close || is_punct(&toks[i], ",") ||
            (semi && is_punct(&toks[i], ";"))) {
            if (tok >= part && tok < i) {
                *pfirst = part;
                *pend = i;
                return 1;
            }
            part = i + 1;
        }
    }
    return 0;
}

// ------------------------------------------------------------------
// Types
// ------------------------------------------------------------------

// The most type names a generic can have ([A, B, ...]).
#define MAX_TYPE_PARAMS 16

// Types: ctype_t (see ctypes.h). A struct / union / enum / typedef is
// T_NAMED: declared in `file`, named by token `tok` there (a typedef's
// name, or a struct tag right before its { body }).

static ctype_t field_type_raw(ctype_t t, const token_t *field);

static int same_type(ctype_t a, ctype_t b) {
    return a.base == T_NAMED && b.base == T_NAMED && a.file == b.file &&
           a.tok == b.tok;
}

// The files whose top-level names can be seen from f: f itself, the
// other files of its module (a folder module), the modules it imports
// (all their files), and its "..." C headers. seen_file(f, k) for k in
// 0 .. seen_count(f) - 1. (A header clc couldn't read has tree NULL.)
static size_t seen_count(const cl_file_t *f) {
    size_t n = part_count(f) + f->header_count;
    for (size_t i = 0; i < f->imp_count; i++) n += part_count(f->imp_modules[i]);
    return n;
}

static const cl_file_t *seen_file(const cl_file_t *f, size_t k) {
    if (k == 0) return f;
    k--;
    for (size_t p = 0; p < part_count(f); p++) {      // f's module
        if (part_of(f, p) == f) continue;
        if (k == 0) return part_of(f, p);
        k--;
    }
    for (size_t i = 0; i < f->imp_count; i++) {
        size_t n = part_count(f->imp_modules[i]);
        if (k < n) return part_of(f->imp_modules[i], k);
        k -= n;
    }
    return f->headers[k];
}

// Is g one of the files where f's plain names (no module prefix) are
// declared: f itself or one of its C headers?
static int plain_names_in(const cl_file_t *f, const cl_file_t *g) {
    return g->tree && (g == f || g->is_header);
}

// The definition of  struct / union / enum tag { ... }  seen from f: sets *file and
// *tag (the tag token in the definition). Returns 0 if not found.
static int find_tag(const cl_file_t *f, const token_t *tag,
                    const cl_file_t **file, size_t *tok) {
    for (size_t k = 0; k < seen_count(f); k++) {
        const cl_file_t *g = seen_file(f, k);
        if (!g->tree) continue;
        const token_t *toks = g->tokens.items;
        for (size_t i = 0; i < g->tree->kid_count; i++) {
            const node_t *d = g->tree->kids[i];
            if (d->kind != NODE_DECL) continue;
            for (size_t j = d->first; j + 2 <= d->last; j++) {
                if ((is_name(&toks[j], "struct") || is_name(&toks[j], "union") ||
                     is_name(&toks[j], "enum")) &&
                    same_text(&toks[j + 1], tag) && is_punct(&toks[j + 2], "{")) {
                    *file = g;
                    *tok = j + 1;
                    return 1;
                }
            }
        }
    }
    return 0;
}

// The top-level typedef in g whose name has the text of t, or NO_TOKEN.
static size_t find_typedef(const cl_file_t *g, const token_t *t) {
    const token_t *toks = g->tokens.items;
    for (size_t i = 0; i < g->tree->kid_count; i++) {
        const node_t *d = g->tree->kids[i];
        if (d->kind != NODE_DECL) continue;
        int is_typedef = 0;
        for (size_t j = d->first; j <= d->last; j++) {
            if (is_name(&toks[j], "typedef")) is_typedef = 1;
        }
        if (!is_typedef) continue;
        for (size_t k = 0; k < d->name_count; k++) {
            if (same_text(&toks[d->names[k]], t)) return d->names[k];
        }
    }
    return NO_TOKEN;
}

static ctype_t resolve_type(const cl_file_t *f, size_t i);
static ctype_t generic_struct_type(const cl_file_t *f, size_t open);

// The top-level declaration in g that declares token tok, or NULL.
static const node_t *decl_of(const cl_file_t *g, size_t tok) {
    for (size_t i = 0; i < g->tree->kid_count; i++) {
        const node_t *d = g->tree->kids[i];
        if (d->kind == NODE_DECL && tok >= d->first && tok <= d->last) return d;
    }
    return NULL;
}

// How many * the typedef named by token tok in g has inside it:
// typedef node_t *list;  -> 1 (plus node_t's own, if it is a typedef).
static int typedef_depth(const cl_file_t *g, size_t tok) {
    const node_t *d = decl_of(g, tok);
    size_t first, end;
    if (!d || !find_part(g->tokens.items, d->first, d->last, tok, 0, &first, &end)) {
        return 0;
    }
    int n = stars(g->tokens.items, first, tok);
    ctype_t base = resolve_type(g, type_token(g->tokens.items, d->first, tok));
    return n + base.depth;      // a struct tag has depth 0
}

// Types with arguments ([int]pair) keep their arguments in memory that
// is never freed: clc runs once and ends, and they are small.
static ctype_t *new_args(size_t n) {
    ctype_t *a = calloc(n ? n : 1, sizeof *a);
    if (!a) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    return a;
}

// A module type named by token i of f whose C name was replaced by ""
// (inside [geo.t]list, where the version's name goes on "list"): geo.t,
// or t of f's own module or of a module imported as _. Sets *t.
static int module_type_by_text(const cl_file_t *f, size_t i, ctype_t *t) {
    const char *r = f->replace ? f->replace[i] : NULL;
    if (!r || r[0] != '\0') return 0;
    token_t name = f->tokens.items[i];
    const char *dot = memchr(name.start, '.', name.len);
    const cl_file_t *mods[64];
    size_t nm = 0;
    if (dot) {                                       // geo.t
        size_t plen = (size_t)(dot - name.start);
        for (size_t k = 0; k < f->imp_count && nm == 0; k++) {
            const char *p = f->imp_prefixes[k];
            if (p && strlen(p) == plen && memcmp(p, name.start, plen) == 0) {
                mods[nm++] = f->imp_modules[k];
            }
        }
        name.len -= plen + 1;
        name.start = dot + 1;
    } else {                                         // t
        if (f->module) mods[nm++] = f;
        for (size_t k = 0; k < f->imp_count && nm < 64; k++) {
            if (!f->imp_prefixes[k]) mods[nm++] = f->imp_modules[k];
        }
    }
    for (size_t k = 0; k < nm; k++) {
        for (size_t p = 0; p < part_count(mods[k]); p++) {
            const cl_file_t *g = part_of(mods[k], p);
            for (size_t j = 0; j < g->top_count; j++) {
                if (g->top_is_type[j] && same_text(&g->tokens.items[g->top[j]], &name)) {
                    *t = UNKNOWN_TYPE;
                    t->base = T_NAMED;
                    t->file = g;
                    t->tok = g->top[j];
                    t->depth = typedef_depth(g, t->tok);
                    return 1;
                }
            }
        }
    }
    return 0;
}

// A plain List inside a #generic module (token i of f, not [..]List and
// not its definition): the generic struct with the module's type names,
// [Type]List. Sets *t.
static int module_generic_struct(const cl_file_t *f, size_t i, ctype_t *t) {
    const token_t *toks = f->tokens.items;
    if (toks[i].kind != TOK_NAME || (i > 0 && is_punct(&toks[i - 1], "]")) ||
        is_punct(&toks[i + 1], "{")) {
        return 0;
    }
    const cl_file_t *owner;
    const node_t *def = generic_in(f, &toks[i], 1, &owner);
    if (!def || !def->module_generic) return 0;
    ctype_t *args = new_args(def->name_count);
    for (size_t k = 0; k < def->name_count; k++) {
        args[k] = resolve_type(owner, def->names[k]);   // Type: a named type
    }
    *t = UNKNOWN_TYPE;
    t->base = T_NAMED;
    t->file = owner;
    t->tok = generic_name_token(owner, def);
    t->args = args;
    t->arg_count = def->name_count;
    return 1;
}

// [int, char *]record at token `open`: the generic struct record with
// arguments int and char *. Unknown if record is not a generic struct.
static const char *pointer_text(const cl_file_t *g, size_t first, size_t end,
                                size_t open);

// (In [ ] the tokens after the first are "": the version's name is on
// the first. There the tokens are read as written.)
static int in_brackets;

// Slices: elem[..] is [elem]slice of clc's slice code (cl_slices).
static int is_slice(ctype_t t) {
    return t.args && t.file == cl_slices && t.arg_count == 1 && t.depth == 0;
}

static ctype_t slice_type(ctype_t elem) {
    ctype_t t = UNKNOWN_TYPE;
    const node_t *def = slice_generic("slice");
    if (!def || (elem.base == T_UNKNOWN && !elem.name)) return t;   // (T in a generic)
    ctype_t *args = new_args(1);
    args[0] = elem;
    t.base = T_NAMED;
    t.file = cl_slices;
    t.tok = generic_name_token(cl_slices, def);
    t.args = args;
    t.arg_count = 1;
    return t;
}

// The [ of the last [..] in toks[first .. end-1] (outside ( )), or
// NO_TOKEN: const char *[..] s, int[..][..] grid.
static size_t slice_mark(const token_t *toks, size_t first, size_t end) {
    size_t found = NO_TOKEN;
    for (size_t i = first; i < end; i++) {
        if (is_punct(&toks[i], "[") && i + 2 < end && is_punct(&toks[i + 1], "..") &&
            is_punct(&toks[i + 2], "]")) {
            found = i;
            i += 2;
        } else if (is_open(&toks[i])) {
            i = match(toks, i);
        }
    }
    return found;
}

static ctype_t written_type(const cl_file_t *f, size_t first, size_t end);

// Is there a const before the first * of toks[first .. end-1]? (const
// char *, char const *: the char is const.)
static int base_const(const token_t *toks, size_t first, size_t end) {
    for (size_t i = first; i < end; i++) {
        if (is_punct(&toks[i], "*") || is_punct(&toks[i], "[")) return 0;
        if (is_name(&toks[i], "const")) return 1;
    }
    return 0;
}

// elem[..] (with the [..] at mark) and the * after it up to end.
static ctype_t slice_written(const cl_file_t *f, size_t first, size_t mark,
                             size_t end) {
    ctype_t t = slice_type(written_type(f, first, mark));
    if (t.base != T_UNKNOWN) t.depth += stars(f->tokens.items, mark + 3, end);
    return t;
}

// A type written in [ ] (toks[first .. end-1]): int, char *, [int]pair,
// int[..], or a function pointer void (*)(int).
static ctype_t written_type(const cl_file_t *f, size_t first, size_t end) {
    const token_t *toks = f->tokens.items;
    size_t mark = slice_mark(toks, first, end);
    if (mark != NO_TOKEN) return slice_written(f, first, mark, end);
    for (size_t i = first; i + 3 < end; i++) {
        if (is_punct(&toks[i], "(") && is_punct(&toks[i + 1], "*") &&
            is_punct(&toks[i + 2], ")") && is_punct(&toks[i + 3], "(")) {
            in_brackets = 1;
            const char *text = pointer_text(f, first, i, i + 3);
            in_brackets = 0;
            if (!text) return UNKNOWN_TYPE;
            ctype_t t = UNKNOWN_TYPE;
            t.base = T_FUNC;
            t.name = text;
            t.name_len = strlen(text);
            return t;
        }
    }
    ctype_t t = resolve_type(f, type_token(toks, first, end));
    t.depth += stars(toks, first, end);
    t.is_const = base_const(toks, first, end);
    // (const char *[]){ ... }: an array (its [ ] at the end)
    for (size_t i = first; i < end; i++) {
        if (is_punct(&toks[i], "(")) {
            i = match(toks, i);
        } else if (is_punct(&toks[i], "[") && i > first) {
            t.depth++;
            t.arrays++;
            i = match(toks, i);
        }
    }
    return t;
}

static ctype_t generic_struct_type(const cl_file_t *f, size_t open) {
    const token_t *toks = f->tokens.items;
    size_t close = match(toks, open);
    ctype_t t = UNKNOWN_TYPE;
    const cl_file_t *owner;
    const node_t *def = toks[close + 1].kind == TOK_NAME
        ? generic_lookup(f, close + 1, 1, &owner) : NULL;
    if (!def) return t;

    ctype_t *args = new_args(def->name_count);
    size_t n = 0, part = open + 1;
    for (size_t i = open + 1; i <= close && n < def->name_count; i++) {
        if (i < close && is_open(&toks[i])) {
            i = match(toks, i);
            continue;
        }
        if (i == close || is_punct(&toks[i], ",")) {
            args[n++] = written_type(f, part, i);
            part = i + 1;
        }
    }
    t.base = T_NAMED;
    t.file = owner;                         // where [K, V] struct record is
    t.tok = generic_name_token(owner, def);
    t.args = args;
    t.arg_count = n;
    return t;
}

// The type named at token i of file f (depth: the * inside a typedef):
//   int, unsigned long, char, ...  ->  built in
//   struct / union / enum tag       ->  its definition
//   bitset.t, t (a module type: f->replace has its C name)
//   t (a typedef at the top of f)
//   tag (a struct / union / enum name without the word struct)
//   uint64_t, size_t, ...           ->  standard (platform facts)
//   anything else                   ->  unknown (its name kept for messages)
static ctype_t resolve_type(const cl_file_t *f, size_t i) {
    const token_t *toks = f->tokens.items;
    ctype_t t = UNKNOWN_TYPE;
    if (i == NO_TOKEN) return t;

    if (is_builtin_word(&toks[i])) return builtin_type(toks, i, f->tokens.count);

    if (is_punct(&toks[i], "[")) return generic_struct_type(f, i);
    if ((is_name(&toks[i], "struct") || is_name(&toks[i], "union")) &&
        module_generic_struct(f, i + 1, &t)) {
        return t;                                    // struct List: [Type]List
    }
    if (module_generic_struct(f, i, &t)) return t;   // List: [Type]List

    if (is_name(&toks[i], "struct") || is_name(&toks[i], "union") ||
        is_name(&toks[i], "enum")) {
        if (toks[i + 1].kind != TOK_NAME) return t;
        if (is_punct(&toks[i + 2], "{")) {           // defined right here
            t.base = T_NAMED;
            t.file = f;
            t.tok = i + 1;
        } else if (find_tag(f, &toks[i + 1], &t.file, &t.tok)) {
            t.base = T_NAMED;
        }
        return t;
    }
    if (toks[i].kind != TOK_NAME) return t;

    if (module_type_by_text(f, i, &t)) return t;

    const char *c = module_c_name(f, i);
    if (c) {
        // a module type: find which module and its typedef
        for (size_t k = 0; k < seen_count(f); k++) {
            const cl_file_t *m = seen_file(f, k);
            if (!m->module) continue;
            for (size_t j = 0; j < m->top_count; j++) {
                if (m->top_is_type[j] &&
                    is_c_name(c, m->c_module, &m->tokens.items[m->top[j]])) {
                    t.base = T_NAMED;
                    t.file = m;
                    t.tok = m->top[j];
                    t.depth = typedef_depth(m, t.tok);
                    return t;
                }
            }
        }
        return t;
    }

    for (size_t k = 0; k < seen_count(f); k++) {     // f, then its headers
        const cl_file_t *g = seen_file(f, k);
        if (!plain_names_in(f, g)) continue;
        size_t td = find_typedef(g, &toks[i]);
        if (td != NO_TOKEN) {
            t.base = T_NAMED;
            t.file = g;
            t.tok = td;
            t.depth = typedef_depth(g, td);
            return t;
        }
    }
    // point  ->  struct point { ... }  (struct names work without "struct")
    if (find_tag(f, &toks[i], &t.file, &t.tok)) {
        t.base = T_NAMED;
        return t;
    }
    t = std_type(&toks[i]);                          // uint64_t, size_t, ...
    if (t.base == T_UNKNOWN) {
        t.name = toks[i].start;                      // FILE: unknown, but
        t.name_len = toks[i].len;                    // say its name
    }
    return t;
}

// Is t one of its module's types (then x.name() looks in that module)?
static int is_module_type(ctype_t t) {
    if (t.base != T_NAMED || !t.file->module) return 0;
    for (size_t i = 0; i < t.file->top_count; i++) {
        if (t.file->top[i] == t.tok && t.file->top_is_type[i]) return 1;
    }
    return 0;
}

// The type of the name declared at token `name` in toks[first .. ],
// where its part (after the last ,) starts at `part`.
static ctype_t declared_type(const cl_file_t *f, size_t first, size_t part,
                             size_t name) {
    const token_t *toks = f->tokens.items;
    if (is_punct(&toks[name + 1], "(")) return UNKNOWN_TYPE;   // a function
    // void (*fp)(int): a function pointer (in the first part only)
    if (name >= 2 && part == first && is_punct(&toks[name - 1], "*") &&
        is_punct(&toks[name - 2], "(") && is_punct(&toks[name + 1], ")") &&
        is_punct(&toks[name + 2], "(")) {
        const char *text = pointer_text(f, first, name - 2, name + 2);
        if (!text) return UNKNOWN_TYPE;
        ctype_t t = UNKNOWN_TYPE;
        t.base = T_FUNC;
        t.name = text;
        t.name_len = strlen(text);
        return t;
    }
    ctype_t t = resolve_type(f, type_token(toks, first, name));
    t.depth += stars(toks, part, name);      // (not the * of (*p): in its ( ))
    t.is_const = base_const(toks, first, name);

    // after the name: int a[3], int s[..], int rows[3][..], int (*p)[..]
    size_t j = name + 1;
    int pointer = is_punct(&toks[j], ")") && is_punct(&toks[j + 1], "[");
    if (pointer) j++;
    int sizes = 0, slices = 0;
    while (is_punct(&toks[j], "[")) {
        if (is_punct(&toks[j + 1], "..") && is_punct(&toks[j + 2], "]")) {
            slices++;
            j += 3;
        } else {
            if (slices) return UNKNOWN_TYPE;   // int a[..][3]: not supported
            sizes++;
            j = match(toks, j) + 1;
        }
    }
    for (int k = 0; k < slices; k++) t = slice_type(t);   // the last [..] first
    if (t.base == T_UNKNOWN && !t.name) return t;
    t.arrays = sizes;
    t.depth += sizes;
    if (pointer) {                            // (*p)[3]: a pointer to it
        for (size_t k = part; k < name; k++) {
            if (is_punct(&toks[k], "(")) {
                t.depth += stars(toks, k + 1, name);
                break;
            }
        }
        t.arrays = 0;
    }
    return t;
}

// The { body } of struct type t: sets *file, *open, *close.
static int struct_body(ctype_t t, const cl_file_t **file, size_t *open,
                       size_t *close) {
    if (t.base != T_NAMED) return 0;
    const cl_file_t *g = t.file;
    const token_t *toks = g->tokens.items;
    if (t.tok > 0 && is_name(&toks[t.tok - 1], "enum")) return 0;   // no fields

    if (is_punct(&toks[t.tok + 1], "{")) {             // struct tag { ... }
        *file = g;
        *open = t.tok + 1;
        *close = match(toks, *open);
        return 1;
    }
    // typedef struct [tag] { ... } t;   or   typedef struct tag t;
    for (size_t i = 0; i < g->tree->kid_count; i++) {
        const node_t *d = g->tree->kids[i];
        if (d->kind != NODE_DECL || t.tok < d->first || t.tok > d->last) continue;
        // typedef node_t *list;  -> node_t's body
        size_t base = type_token(toks, d->first, t.tok);
        if (base != NO_TOKEN && !is_name(&toks[base], "struct") &&
            !is_name(&toks[base], "union")) {
            ctype_t b = resolve_type(g, base);
            return b.base == T_NAMED && b.tok != t.tok &&
                   struct_body(b, file, open, close);
        }
        for (size_t j = d->first; j < t.tok; j++) {
            if (!is_name(&toks[j], "struct") && !is_name(&toks[j], "union")) continue;
            size_t k = j + 1;
            if (toks[k].kind == TOK_NAME) {
                if (!is_punct(&toks[k + 1], "{")) {      // typedef struct tag t;
                    ctype_t tag = UNKNOWN_TYPE;
                    if (!find_tag(g, &toks[k], &tag.file, &tag.tok)) return 0;
                    tag.base = T_NAMED;
                    return struct_body(tag, file, open, close);
                }
                k++;
            }
            if (!is_punct(&toks[k], "{")) return 0;
            *file = g;
            *open = k;
            *close = match(toks, k);
            return 1;
        }
    }
    return 0;
}

// The generic ([T] ...) in g whose definition holds token tok, or NULL.
static const node_t *generic_def_of(const cl_file_t *g, size_t tok) {
    for (size_t i = 0; i < g->tree->kid_count; i++) {
        const node_t *d = g->tree->kids[i];
        if (d->kind == NODE_GENERIC_DEF && tok >= d->first && tok <= d->last) return d;
    }
    return NULL;
}

// Is t one of def's type names (T, written alone)? Its index, or -1.
static int type_param_index(const cl_file_t *g, const node_t *def, ctype_t t) {
    if (!def || t.base != T_UNKNOWN || !t.name || t.args) return -1;
    for (size_t k = 0; k < def->name_count; k++) {
        const token_t *p = &g->tokens.items[def->names[k]];
        if (p->len == t.name_len && memcmp(p->start, t.name, p->len) == 0) {
            return (int)k;
        }
    }
    return -1;
}

// t with def's type names replaced by args: T -> int, T * -> int *,
// [T]pair -> [int]pair.
static ctype_t substitute_type(const cl_file_t *g, const node_t *def,
                               const ctype_t *args, ctype_t t) {
    int k = type_param_index(g, def, t);
    if (k >= 0) {
        ctype_t r = args[k];
        r.depth += t.depth;
        return r;
    }
    if (t.args) {
        ctype_t *a = new_args(t.arg_count);
        for (size_t i = 0; i < t.arg_count; i++) {
            a[i] = substitute_type(g, def, args, t.args[i]);
        }
        t.args = a;
    }
    return t;
}

// The type of field `field` of struct type t (UNKNOWN_TYPE if none).
// For a generic struct ([int]pair) its type names become the arguments.
static ctype_t field_type(ctype_t t, const token_t *field) {
    ctype_t ft = field_type_raw(t, field);
    if (t.args) ft = substitute_type(t.file, generic_def_of(t.file, t.tok), t.args, ft);
    return ft;
}

static ctype_t field_type_raw(ctype_t t, const token_t *field) {
    const cl_file_t *g;
    size_t open, close;
    if (!struct_body(t, &g, &open, &close)) return UNKNOWN_TYPE;

    const token_t *toks = g->tokens.items;
    size_t part = open + 1;
    for (size_t i = open + 1; i <= close; i++) {
        if (i < close && is_open(&toks[i])) {
            i = match(toks, i);
            continue;
        }
        if (i == close || is_punct(&toks[i], ";") || is_punct(&toks[i], ",")) {
            size_t name = declarator_name(toks, part, i);
            if (name != NO_TOKEN && same_text(&toks[name], field)) {
                // the type is at the start of the field's declaration
                // (int a, *b; -> both after the last ;)
                size_t decl = part;
                while (decl > open + 1 && !is_punct(&toks[decl - 1], ";")) decl--;
                return declared_type(g, decl, part, name);   // also int[..], int a[3]
            }
            part = i + 1;
        }
    }
    return UNKNOWN_TYPE;
}

// Does struct type t have a field with the text of `field`?
static int has_field(ctype_t t, const token_t *field) {
    const cl_file_t *g;
    size_t open, close;
    if (!struct_body(t, &g, &open, &close)) return 0;
    const token_t *toks = g->tokens.items;
    size_t part = open + 1;
    for (size_t i = open + 1; i <= close; i++) {
        if (i < close && is_open(&toks[i])) {
            i = match(toks, i);
            continue;
        }
        if (i == close || is_punct(&toks[i], ";") || is_punct(&toks[i], ",")) {
            size_t name = declarator_name(toks, part, i);
            if (name != NO_TOKEN && same_text(&toks[name], field)) return 1;
            part = i + 1;
        }
    }
    return 0;
}

// ------------------------------------------------------------------
// Functions and top-level items
// ------------------------------------------------------------------

// The top-level item (function or declaration) in g that declares a
// name with the text of t: sets *item and *name. Returns 0 if none.
static int find_item(const cl_file_t *g, const token_t *t, const node_t **item,
                     size_t *name) {
    const token_t *toks = g->tokens.items;
    const node_t *found = NULL;
    size_t found_name = NO_TOKEN;
    for (size_t i = 0; i < g->tree->kid_count; i++) {
        const node_t *n = g->tree->kids[i];
        if (n->kind == NODE_FUNC && n->name != NO_TOKEN &&
            same_text(&toks[n->name], t)) {
            *item = n;                      // a definition wins
            *name = n->name;
            return 1;
        }
        if (n->kind == NODE_DECL && !found) {
            for (size_t k = 0; k < n->name_count; k++) {
                if (same_text(&toks[n->names[k]], t)) {
                    found = n;
                    found_name = n->names[k];
                }
            }
        }
    }
    *item = found;
    *name = found_name;
    return found != NULL;
}

// The same, in any file of m's module: also sets *owner (the file).
static int module_find_item(const cl_file_t *m, const token_t *t,
                            const node_t **item, size_t *name,
                            const cl_file_t **owner) {
    for (size_t p = 0; p < part_count(m); p++) {
        if (find_item(part_of(m, p), t, item, name)) {
            *owner = part_of(m, p);
            return 1;
        }
    }
    return 0;
}

// The type of the top-level item `name` (declared by `item`) in g: a
// function gives its return type, a variable its type.
static ctype_t item_type(const cl_file_t *g, const node_t *item, size_t name,
                         int want_function) {
    const token_t *toks = g->tokens.items;
    int is_function = item->kind == NODE_FUNC || is_punct(&toks[name + 1], "(");
    if (is_function != want_function) return UNKNOWN_TYPE;

    size_t part = item->first;
    if (item->kind == NODE_DECL) {
        size_t end;
        find_part(toks, item->first, item->last, name, 0, &part, &end);
    }
    if (is_function) {
        size_t mark = slice_mark(toks, part, name);          // int[..] f(...)
        if (mark != NO_TOKEN) return slice_written(g, part, mark, name);
        ctype_t t = resolve_type(g, type_token(toks, item->first, name));
        t.depth += stars(toks, part, name);
        return t;
    }
    return declared_type(g, item->first, part, name);
}

// Adds token i of g to a type's C text (its C name when renamed; hidden
// tokens, like a parameter's default value, are left out).
// While set, add_type_token writes generic def's type names (T) as
// these C texts: the type of [int]max is int (*)(int, int).
static const cl_file_t *subst_file;
static const node_t *subst_def;
static char **subst_texts;

static void add_type_token(const cl_file_t *g, size_t i, strbuf_t *b) {
    if (g->hidden && g->hidden[i]) return;
    const token_t *t = &g->tokens.items[i];
    if (subst_def && g == subst_file && t->kind == TOK_NAME) {
        for (size_t k = 0; k < subst_def->name_count; k++) {
            const token_t *p = &g->tokens.items[subst_def->names[k]];
            if (p->len == t->len && memcmp(p->start, t->start, t->len) == 0) {
                type_text_add(b, subst_texts[k], strlen(subst_texts[k]));
                return;
            }
        }
    }
    if (g->replace && g->replace[i] && !(in_brackets && !g->replace[i][0])) {
        const char *r = g->replace[i];
        if (strncmp(r, "static ", 7) == 0) r += 7;   // in static { }: not the type
        type_text_add(b, r, strlen(r));
    } else {
        type_text_add(b, t->start, t->len);
    }
}

// Is token i __attribute__((...)) or __declspec(...)? Then *last is its
// last token.
static int skip_attribute(const token_t *toks, size_t i, size_t *last) {
    const token_t *t = &toks[i];
    if (t->kind != TOK_NAME || !(tok_is(t, "__attribute__") || tok_is(t, "__declspec"))) {
        return 0;
    }
    *last = is_punct(&toks[i + 1], "(") ? match(toks, i + 1) : i;
    return 1;
}

// The parameter's name in part toks[first .. end-1] (int n, const char *s,
// int (*cmp)(int), int a[]), or NO_TOKEN (int, const char *, struct p).
static size_t param_name_token(const token_t *toks, size_t first, size_t end) {
    size_t type = type_token(toks, first, end);
    size_t last = NO_TOKEN;
    for (size_t i = first; i < end; i++) {
        size_t skip;
        if (skip_attribute(toks, i, &skip)) {
            i = skip;
            continue;
        }
        if (is_punct(&toks[i], "(") && is_punct(&toks[i + 1], "*")) {
            // int (*cmp)(int): the name is inside
            size_t close = match(toks, i);
            for (size_t j = i + 1; j < close; j++) {
                if (toks[j].kind == TOK_NAME && !is_qualifier(&toks[j])) return j;
            }
            return NO_TOKEN;
        }
        if (is_open(&toks[i])) {
            i = match(toks, i);
            continue;
        }
        if (toks[i].kind == TOK_NAME) last = i;
    }
    if (last == NO_TOKEN || last == type || is_type_word(&toks[last]) ||
        is_qualifier(&toks[last])) {
        return NO_TOKEN;
    }
    if (last > first && toks[last - 1].kind == TOK_NAME &&
        (tok_is(&toks[last - 1], "struct") || tok_is(&toks[last - 1], "union") ||
         tok_is(&toks[last - 1], "enum"))) {
        return NO_TOKEN;                              // struct point
    }
    return last;
}

// The C text of a pointer to function `name` (item of g), like
// "void (*)(int)" or "char *(*)(const char *, size_t)", made once (kept
// for the whole run). NULL if clc can't write it.
static const char *function_pointer_text(const cl_file_t *g, const node_t *item,
                                         size_t name) {
    const token_t *toks = g->tokens.items;
    if (!is_punct(&toks[name + 1], "(")) return NULL;
    size_t start = item->first;
    if (item->kind == NODE_DECL) {
        size_t end;
        if (!find_part(toks, item->first, item->last, name, 0, &start, &end)) return NULL;
        if (start != item->first) return NULL;   // int a, f(void);
    }
    return pointer_text(g, start, name, name + 1);
}

// The C text of a function pointer: return type toks[first .. end-1],
// parameters in the ( ) at open. Kept for the whole run; NULL if clc
// can't write it.
static const char *pointer_text(const cl_file_t *g, size_t first, size_t end,
                                size_t open) {
    const token_t *toks = g->tokens.items;
    size_t close = match(toks, open);
    strbuf_t b = {0};

    // the return type, without static, inline, ...
    for (size_t i = first; i < end; i++) {
        const token_t *t = &toks[i];
        size_t skip;
        if (skip_attribute(toks, i, &skip)) {
            i = skip;
            continue;
        }
        if (is_open(t)) {                         // int (*f(void))(int)
            strbuf_free(&b);
            return NULL;
        }
        if (is_qualifier(t) && !tok_is(t, "const") && !tok_is(t, "volatile")) continue;
        add_type_token(g, i, &b);
    }
    if (!b.len) {
        strbuf_free(&b);
        return NULL;
    }
    type_text_add(&b, "(*)", 3);

    // the parameters, without their names and default values
    type_text_add(&b, "(", 1);
    size_t part = open + 1;
    for (size_t i = open + 1; i <= close; i++) {
        if (i < close && is_open(&toks[i])) {
            i = match(toks, i);
            continue;
        }
        if (i != close && !is_punct(&toks[i], ",")) continue;
        size_t pname = param_name_token(toks, part, i);
        for (size_t k = part; k < i; k++) {
            size_t skip;
            if (skip_attribute(toks, k, &skip)) {
                k = skip;
                continue;
            }
            const token_t *t = &toks[k];
            // restrict doesn't change a function's type (and headers differ)
            if (t->kind == TOK_NAME && (tok_is(t, "restrict") || tok_is(t, "__restrict") ||
                                        tok_is(t, "__restrict__"))) {
                continue;
            }
            if (k != pname) add_type_token(g, k, &b);
        }
        if (i != close) type_text_add(&b, ",", 1);
        part = i + 1;
    }
    type_text_add(&b, ")", 1);

    // kept: the same text is the same string
    static char **texts;
    static size_t count, cap;
    for (size_t i = 0; i < count; i++) {
        if (strcmp(texts[i], b.data) == 0) {
            strbuf_free(&b);
            return texts[i];
        }
    }
    if (count == cap) {
        cap = cap ? cap * 2 : 16;
        char **l = realloc(texts, cap * sizeof *l);
        if (!l) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        texts = l;
    }
    texts[count++] = b.data;
    return b.data;
}

// The type of function `name` (item of g) used as a value: a pointer to
// it (T_FUNC), or unknown.
static ctype_t function_type(const cl_file_t *g, const node_t *item, size_t name) {
    const token_t *toks = g->tokens.items;
    int is_function = item->kind == NODE_FUNC || is_punct(&toks[name + 1], "(");
    if (!is_function) return UNKNOWN_TYPE;
    const char *text = function_pointer_text(g, item, name);
    if (!text) return UNKNOWN_TYPE;
    ctype_t t = UNKNOWN_TYPE;
    t.base = T_FUNC;
    t.name = text;
    t.name_len = strlen(text);
    return t;
}

// A module item named by token i of f (bitset.x, or x with a C name from
// module renames): sets *m and the item. Returns 0 if not a module item.
static int module_item(const cl_file_t *f, size_t i, const cl_file_t **m,
                       const node_t **item, size_t *name) {
    const token_t *t = &f->tokens.items[i];
    const char *dot = memchr(t->start, '.', t->len);
    if (dot) {
        // bs.x: find the module for the prefix bs
        size_t plen = (size_t)(dot - t->start);
        token_t rest = *t;
        rest.start = dot + 1;
        rest.len = t->len - plen - 1;
        for (size_t k = 0; k < f->imp_count; k++) {
            const char *p = f->imp_prefixes[k];
            if (p && strlen(p) == plen && memcmp(p, t->start, plen) == 0) {
                return module_find_item(f->imp_modules[k], &rest, item, name, m);
            }
        }
        return 0;
    }
    const char *c = module_c_name(f, i);
    if (!c) return 0;
    for (size_t k = 0; k < seen_count(f); k++) {
        const cl_file_t *g = seen_file(f, k);
        if (g->module && is_c_name(c, g->c_module, t) && find_item(g, t, item, name)) {
            *m = g;                    // (a folder module: the file with it)
            return 1;
        }
    }
    return 0;
}

// A top-level item named by token i (no module prefix) in f or one of
// its C headers: sets *g and the item. Returns 0 if none.
static int plain_item(const cl_file_t *f, size_t i, const cl_file_t **g,
                      const node_t **item, size_t *name) {
    const token_t *t = &f->tokens.items[i];
    if (module_c_name(f, i)) return 0;               // a module name
    for (size_t k = 0; k < seen_count(f); k++) {
        const cl_file_t *h = seen_file(f, k);
        if (plain_names_in(f, h) && find_item(h, t, item, name)) {
            *g = h;
            return 1;
        }
    }
    return 0;
}

// The parameters' part holding token `param` in function func of g.
static int param_part(const token_t *toks, const node_t *func, size_t param,
                      size_t *first, size_t *end) {
    size_t open = func->name + 1;
    if (!is_punct(&toks[open], "(")) return 0;
    return find_part(toks, open + 1, match(toks, open), param, 0, first, end);
}

static ctype_t param_type(const cl_file_t *g, const node_t *func, size_t param) {
    size_t first, end;
    if (!param_part(g->tokens.items, func, param, &first, &end)) return UNKNOWN_TYPE;
    ctype_t t = declared_type(g, first, first, param);
    t.arrays = 0;                             // int a[] is a pointer
    return t;
}

// ------------------------------------------------------------------
// The walk: variables in scope, types of expressions
// ------------------------------------------------------------------

typedef struct {
    size_t tok;          // the variable's name token
    ctype_t type;
} var_t;

typedef struct {
    cl_file_t *f;
    const token_t *toks;
    var_t *vars;         // the variables in scope, innermost last
    size_t count;
    size_t cap;
    int failed;
    int print;           // clc -types: print types, change nothing
    int indent;
    size_t item;         // the top-level item being walked
    int in_generic;      // inside a [T] generic's body
    // a receiver / $ call of a generic inside a generic (call_target sets
    // these, start_call uses them): its version is made per version
    const node_t *inner_def;
    const cl_file_t *inner_owner;
    char *inner_texts[16];
    size_t inner_count;
} walker_t;

static void add_var(walker_t *w, size_t tok, ctype_t type) {
    if (w->count == w->cap) w->vars = grow(w->vars, &w->cap, sizeof *w->vars);
    w->vars[w->count].tok = tok;
    w->vars[w->count].type = type;
    w->count++;
}

static const var_t *find_var(const walker_t *w, const token_t *name) {
    for (size_t i = w->count; i > 0; i--) {
        if (same_text(&w->toks[w->vars[i - 1].tok], name)) return &w->vars[i - 1];
    }
    return NULL;
}

static void error_w(walker_t *w, size_t i, const char *msg) {
    if (!w->failed) error_at(w->f, i, msg);
    w->failed = 1;
}

static ctype_t expr_type(walker_t *w, const node_t *n);
static int work_out(walker_t *w, const cl_file_t *owner, const node_t *def,
                    const node_t *const *args, size_t nargs, int receiver,
                    size_t err_tok, ctype_t *types, int report);
static ctype_t generic_return_type(const cl_file_t *owner, const node_t *def,
                                   const ctype_t *types);
static void type_texts(const ctype_t *types, size_t n, char **texts);

// Is t (with the text `name`) one of the constants in an enum { } at the
// top of g?
static int enum_in(const cl_file_t *g, const char *name, size_t len) {
    const token_t *toks = g->tokens.items;
    for (size_t i = 0; i < g->tree->kid_count; i++) {
        const node_t *d = g->tree->kids[i];
        if (d->kind != NODE_DECL) continue;
        for (size_t j = d->first; j < d->last; j++) {
            if (!is_name(&toks[j], "enum")) continue;
            size_t k = j + 1;
            if (toks[k].kind == TOK_NAME) k++;
            if (!is_punct(&toks[k], "{")) continue;
            size_t close = match(toks, k);
            for (size_t c = k + 1; c < close; c++) {
                // a constant: a name right after { or ,
                if (toks[c].kind == TOK_NAME && toks[c].len == len &&
                    memcmp(toks[c].start, name, len) == 0 &&
                    (is_punct(&toks[c - 1], "{") || is_punct(&toks[c - 1], ","))) {
                    return 1;
                }
            }
            j = close;
        }
    }
    return 0;
}

// Is token i of f an enum constant (RED, geo.RED, or RED from a module
// imported as _)?
static int is_enum_constant(const cl_file_t *f, size_t i) {
    const token_t *t = &f->tokens.items[i];
    const char *dot = memchr(t->start, '.', t->len);
    if (dot) {                                       // geo.RED
        size_t plen = (size_t)(dot - t->start);
        for (size_t k = 0; k < f->imp_count; k++) {
            const char *p = f->imp_prefixes[k];
            if (p && strlen(p) == plen && memcmp(p, t->start, plen) == 0) {
                const cl_file_t *m = f->imp_modules[k];
                for (size_t q = 0; q < part_count(m); q++) {
                    if (enum_in(part_of(m, q), dot + 1, t->len - plen - 1)) return 1;
                }
                return 0;
            }
        }
        return 0;
    }
    const char *c = module_c_name(f, i);
    for (size_t k = 0; k < seen_count(f); k++) {
        const cl_file_t *g = seen_file(f, k);
        if (c ? (g->module && is_c_name(c, g->c_module, t)) : plain_names_in(f, g)) {
            if (enum_in(g, t->start, t->len)) return 1;
        }
    }
    return 0;
}

// x.name(...) where x's type is a module type: the module function
// `name`, or NULL (then it's plain C: a field or an error for C).
// The module function `name` for a value of module type xt: a plain one
// (returned), or a generic one ([T] void push(...): its function is
// returned and *gdef is set). NULL if none.
// *owner: the file with the function (in a folder module, maybe not the
// file with the type).
// A typedef keeps its type's functions: typedef [char]list.List text;
// in another module: text's own module first, then list (*xt becomes
// the type found there).
static int is_module_type(ctype_t t);
static const node_t *decl_of(const cl_file_t *g, size_t tok);

// One typedef step: word.w -> num.t (UNKNOWN_TYPE if t is no typedef).
static ctype_t typedef_step(ctype_t t) {
    if (t.base != T_NAMED || t.args) return UNKNOWN_TYPE;
    const token_t *toks = t.file->tokens.items;
    if (t.tok > 0 && (is_name(&toks[t.tok - 1], "struct") ||
                      is_name(&toks[t.tok - 1], "union") ||
                      is_name(&toks[t.tok - 1], "enum"))) {
        return UNKNOWN_TYPE;                         // a tag
    }
    const node_t *d = decl_of(t.file, t.tok);
    if (!d) return UNKNOWN_TYPE;
    ctype_t u = resolve_type(t.file, type_token(toks, d->first, t.tok));
    u.depth = t.depth;                   // t.depth has the typedef's * already
    return u;
}

static const node_t *module_function(ctype_t *xt, const token_t *name,
                                     const node_t **gdef,
                                     const cl_file_t **owner) {
    ctype_t first = *xt;
    for (int step = 0; step < 8; step++) {
        *gdef = NULL;
        const node_t *item;
        size_t tok;
        if (module_find_item(xt->file, name, &item, &tok, owner) &&
            item->kind == NODE_FUNC) {
            return item;
        }
        const node_t *def = generic_in(xt->file, name, 0, owner);
        if (def) {
            *gdef = def;
            return def->kids[0];
        }
        ctype_t u = typedef_step(*xt);           // the typedef's type
        while (u.base == T_NAMED && !is_module_type(u)) u = typedef_step(u);
        if (u.base != T_NAMED) {
            *xt = first;
            return NULL;
        }
        *xt = u;
    }
    *xt = first;
    return NULL;
}

static const node_t *method_of(walker_t *w, const node_t *callee, ctype_t *xt,
                               const node_t **gdef, const cl_file_t **owner) {
    *gdef = NULL;
    if (callee->kind != NODE_MEMBER) return NULL;
    const node_t *x = callee->kids[0];       // can be bitset.all too
    *xt = expr_type(w, x);             // p->set() is the same as p.set()
    if (!is_module_type(*xt)) return NULL;
    return module_function(xt, &w->toks[callee->name], gdef, owner);
}

// The name of a $ operator's function: "$set" -> "set".
static token_t op_name(const token_t *op) {
    token_t t = *op;
    t.start++;
    t.len--;
    return t;
}

// a $set b  /  $lsb a: the module function, or NULL (*xt: a's type).
static const node_t *op_function(walker_t *w, const node_t *n, ctype_t *xt,
                                 const node_t **gdef, const cl_file_t **owner) {
    *gdef = NULL;
    *xt = expr_type(w, n->kids[0]);
    if (!is_module_type(*xt)) return NULL;
    token_t name = op_name(&w->toks[n->op]);
    return module_function(xt, &name, gdef, owner);
}

// ------------------------------------------------------------------
// C's arithmetic rules (C11 6.3.1)
// ------------------------------------------------------------------

static ctype_t base_type(base_t b) {
    ctype_t t = UNKNOWN_TYPE;
    t.base = b;
    return t;
}

// What a typedef really is: u64 -> unsigned long, bitset.t -> uint64_t.
// A struct / union / enum stays as it is.
static ctype_t underlying(ctype_t t) {
    for (int guard = 0; t.base == T_NAMED && guard < 32; guard++) {
        const token_t *toks = t.file->tokens.items;
        if (t.tok > 0 && (is_name(&toks[t.tok - 1], "struct") ||
                          is_name(&toks[t.tok - 1], "union") ||
                          is_name(&toks[t.tok - 1], "enum"))) {
            return t;                                // a tag
        }
        const node_t *d = decl_of(t.file, t.tok);
        if (!d) return UNKNOWN_TYPE;
        ctype_t u = declared_type(t.file, d->first, d->first, t.tok);
        if (u.base != T_FUNC) {                    // not void (*name)(int)
            u = resolve_type(t.file, type_token(toks, d->first, t.tok));
        }
        u.depth = t.depth;               // t.depth has the typedef's * already
        t = u;
    }
    return t;
}

static int is_integer(base_t b) {
    return b >= T_BOOL && b <= T_ULLONG;
}

static int is_arith(base_t b) {
    return b >= T_BOOL && b <= T_LDOUBLE;
}

// The base type for arithmetic, or T_UNKNOWN (a pointer, a struct, an
// enum variable — gcc and MSVC differ there — or not known).
static base_t arith_base(ctype_t t) {
    if (t.depth) return T_UNKNOWN;
    ctype_t u = underlying(t);
    return u.depth == 0 && is_arith(u.base) ? u.base : T_UNKNOWN;
}

// bool < char < short < int < long < long long
static int rank(base_t b) {
    switch (b) {
    case T_BOOL:                         return 0;
    case T_CHAR: case T_SCHAR: case T_UCHAR:   return 1;
    case T_SHORT: case T_USHORT:         return 2;
    case T_INT: case T_UINT:             return 3;
    case T_LONG: case T_ULONG:           return 4;
    default:                             return 5;   // long long
    }
}

// Integer promotion: types smaller than int become int (or unsigned int
// if int can't hold all their values). T_UNKNOWN if sizes are not known.
static base_t promote(base_t b) {
    if (!is_integer(b) || rank(b) >= 3) return b;
    int size = base_size(b), int_size = base_size(T_INT);
    if (!size || !int_size) return T_UNKNOWN;
    if (size < int_size || base_signed(b)) return T_INT;
    return T_UINT;                     // e.g. unsigned short as big as int
}

static base_t unsigned_of(base_t b) {
    switch (b) {
    case T_INT:   return T_UINT;
    case T_LONG:  return T_ULONG;
    case T_LLONG: return T_ULLONG;
    default:      return b;
    }
}

// The usual arithmetic conversions: the common type of a op b.
static base_t usual(base_t a, base_t b) {
    if (a == T_UNKNOWN || b == T_UNKNOWN) return T_UNKNOWN;
    if (a == T_LDOUBLE || b == T_LDOUBLE) return T_LDOUBLE;
    if (a == T_DOUBLE || b == T_DOUBLE) return T_DOUBLE;
    if (a == T_FLOAT || b == T_FLOAT) return T_FLOAT;

    a = promote(a);
    b = promote(b);
    if (a == T_UNKNOWN || b == T_UNKNOWN) return T_UNKNOWN;
    if (a == b) return a;
    int sa = base_signed(a), sb = base_signed(b);
    if (sa == sb) return rank(a) > rank(b) ? a : b;
    base_t s = sa ? a : b, u = sa ? b : a;           // signed, unsigned
    if (rank(u) >= rank(s)) return u;
    int ss = base_size(s), us = base_size(u);
    if (!ss || !us) return T_UNKNOWN;
    if (ss > us) return s;                 // s can hold every value of u
    return unsigned_of(s);
}

// The result type with base r: keeps a typedef's name when the result is
// exactly that type (size_t n; n + 1 -> size_t; bitset.t b; b | 1 ->
// bitset.t), else the plain type (int, unsigned long, ...).
static ctype_t keep_name(base_t r, ctype_t a, ctype_t b) {
    if (r == T_UNKNOWN) return UNKNOWN_TYPE;
    if (a.depth == 0 && (a.base == T_NAMED || a.name) && arith_base(a) == r) return a;
    if (b.depth == 0 && (b.base == T_NAMED || b.name) && arith_base(b) == r) return b;
    return base_type(r);
}

static int same_c_type(ctype_t a, ctype_t b);

static int same_whole_type(ctype_t a, ctype_t b) {
    if (!(a.base == b.base && a.depth == b.depth && a.file == b.file &&
          a.tok == b.tok && a.name_len == b.name_len &&
          (a.name == b.name ||
           (a.name && b.name && memcmp(a.name, b.name, a.name_len) == 0)))) {
        return 0;
    }
    if (a.arg_count != b.arg_count) return 0;
    for (size_t i = 0; i < a.arg_count; i++) {      // [int]pair vs [long]pair
        if (!same_c_type(a.args[i], b.args[i])) return 0;
    }
    return 1;
}

// Is n the number 0 (a null pointer in  p ? q : 0 )?
static int is_zero(const walker_t *w, const node_t *n) {
    while (n->kind == NODE_PAREN) n = n->kids[0];
    return n->kind == NODE_NUMBER && tok_is(&w->toks[n->first], "0");
}

// The type of a op b (binary operators, not = , $ <<<).
// Is t one of the type names (T) of the generic being walked?
static int is_type_param(const walker_t *w, ctype_t t) {
    if (!w->in_generic || t.base != T_UNKNOWN || !t.name || t.depth || t.args) {
        return 0;
    }
    const node_t *def = w->f->tree->kids[w->item];
    for (size_t k = 0; k < def->name_count; k++) {
        const token_t *p = &w->toks[def->names[k]];
        if (p->len == t.name_len && memcmp(p->start, t.name, t.name_len) == 0) {
            return 1;
        }
    }
    return 0;
}

static ctype_t binary_type(walker_t *w, const node_t *n, const token_t *op) {
    // comparisons and logic: always int
    static const char *to_int[] = {"<", ">", "<=", ">=", "==", "!=", "&&", "||"};
    for (size_t i = 0; i < sizeof to_int / sizeof to_int[0]; i++) {
        if (tok_is(op, to_int[i])) return base_type(T_INT);
    }

    ctype_t a = expr_type(w, n->kids[0]);
    ctype_t b = expr_type(w, n->kids[1]);

    // Inside a generic: T op T and T op 1 are T. In C, n - 1 with a char
    // n would be an int, but passing it on (fact(n - 1)) turns it back
    // into T: the same as writing [T]fact(n - 1).
    int ta = is_type_param(w, a), tb = is_type_param(w, b);
    if (ta && (tb ? a.name_len == b.name_len &&
                    memcmp(a.name, b.name, a.name_len) == 0
                  : b.depth == 0 && is_arith(arith_base(b)))) {
        return a;
    }
    if (tb && !ta && a.depth == 0 && is_arith(arith_base(a)) &&
        !tok_is(op, "<<") && !tok_is(op, ">>")) {
        return b;
    }

    if (tok_is(op, "<<") || tok_is(op, ">>")) {      // the left side, promoted
        base_t l = arith_base(a);
        if (!is_integer(l)) return UNKNOWN_TYPE;
        return keep_name(promote(l), a, UNKNOWN_TYPE);
    }
    if (tok_is(op, "+") || tok_is(op, "-")) {
        // pointers: p + 1, 1 + p, p - 1 are pointers; p - q is ptrdiff_t
        if (a.depth && b.depth && tok_is(op, "-")) return std_type_of(STD_PTRDIFF_T);
        if (a.depth && !b.depth) return a;
        if (b.depth && !a.depth && tok_is(op, "+")) return b;
    }
    base_t ab = arith_base(a), bb = arith_base(b);
    if ((tok_is(op, "%") || tok_is(op, "&") || tok_is(op, "|") || tok_is(op, "^")) &&
        (!is_integer(ab) || !is_integer(bb))) {
        return UNKNOWN_TYPE;                         // integers only
    }
    return keep_name(usual(ab, bb), a, b);           // + - * / % & | ^
}

// ------------------------------------------------------------------
// Generics: working out T from the arguments
// ------------------------------------------------------------------

static void expr_text(walker_t *w, const node_t *n, char *buf, size_t size);

// How type t is written in C, for a generic's version: "int", "char *",
// "uint64_t", "struct point", "cl_module_bitset_t".
static void type_c_spelling(ctype_t t, strbuf_t *out) {
    if (t.args) {                                    // [int]pair -> pair__int
        const node_t *def = generic_def_of(t.file, t.tok);
        char *texts[MAX_TYPE_PARAMS];
        size_t n = t.arg_count < MAX_TYPE_PARAMS ? t.arg_count : MAX_TYPE_PARAMS;
        for (size_t i = 0; i < n; i++) {
            strbuf_t b = {0};
            // const char[..]: slice__const_char (const is kept for slices)
            if (t.file == cl_slices && t.args[i].is_const) strbuf_add_str(&b, "const ");
            type_c_spelling(t.args[i], &b);
            texts[i] = b.data;
        }
        char *name = def ? generic_version_name(t.file, def, texts) : NULL;
        if (name) strbuf_add_str(out, name);
        free(name);
        for (size_t i = 0; i < n; i++) free(texts[i]);
        if (t.depth) strbuf_add_str(out, " ");
        for (int i = 0; i < t.depth; i++) strbuf_add_str(out, "*");
        return;
    }
    if (t.name) {
        strbuf_add(out, t.name, t.name_len);            // uint64_t, FILE
    } else if (t.base == T_NAMED) {
        const token_t *toks = t.file->tokens.items;
        const token_t *n = &toks[t.tok];
        if (t.file->module) {
            strbuf_add_str(out, "cl_module_");
            strbuf_add_str(out, t.file->c_module);
            strbuf_add_str(out, "_");
            strbuf_add(out, n->start, n->len);
        } else {
            // struct point from a C header: "struct point"; in c-like
            // files the name alone (it has its typedef, and [point]pair
            // must give the same version name as a worked-out point)
            if (t.file->is_header && t.tok > 0 &&
                (is_name(&toks[t.tok - 1], "struct") ||
                 is_name(&toks[t.tok - 1], "union") ||
                 is_name(&toks[t.tok - 1], "enum"))) {
                strbuf_add(out, toks[t.tok - 1].start, toks[t.tok - 1].len);
                strbuf_add_str(out, " ");
            }
            strbuf_add(out, n->start, n->len);
        }
    } else {
        strbuf_add_str(out, base_c_name(t.base));
    }
    if (t.depth) strbuf_add_str(out, " ");
    for (int i = 0; i < t.depth; i++) strbuf_add_str(out, "*");
}

// Is n a plain number (5, -5, 2.5, 'a', (5))? Sets its token and sign.
static int plain_number(const walker_t *w, const node_t *n, size_t *tok,
                        int *negative) {
    *negative = 0;
    while (n->kind == NODE_PAREN ||
           (n->kind == NODE_UNARY && (is_punct(&w->toks[n->op], "-") ||
                                      is_punct(&w->toks[n->op], "+")))) {
        if (n->kind == NODE_UNARY && is_punct(&w->toks[n->op], "-")) *negative = !*negative;
        n = n->kids[0];
    }
    if (n->kind != NODE_NUMBER && n->kind != NODE_CHAR) return 0;
    *tok = n->first;
    return 1;
}

// Are a and b the same C type? (size_t and unsigned long are: C sees one
// type; a typedef only gives it another name.)
static int same_c_type(ctype_t a, ctype_t b) {
    if (same_whole_type(a, b)) return 1;
    ctype_t ua = underlying(a), ub = underlying(b);
    if (ua.base == T_UNKNOWN || ua.base != ub.base || ua.depth != ub.depth) return 0;
    if (ua.base == T_FUNC) {                          // void (*)(int)
        return ua.name_len == ub.name_len && memcmp(ua.name, ub.name, ua.name_len) == 0;
    }
    return ua.base != T_NAMED || (ua.file == ub.file && ua.tok == ub.tok);
}

static void error_w(walker_t *w, size_t i, const char *msg);

// Does type pattern p use one of def's type names (T, T *, [T]pair)?
static int uses_param(const cl_file_t *g, const node_t *def, ctype_t p) {
    if (type_param_index(g, def, p) >= 0) return 1;
    for (size_t i = 0; i < p.arg_count; i++) {
        if (uses_param(g, def, p.args[i])) return 1;
    }
    return 0;
}

typedef struct {
    int k;               // which type name
    ctype_t type;        // what it is here
} binding_t;

// Matches parameter type p (written with def's type names) with argument
// type a: T * with int * gives T = int, [T]pair * with [int]pair * gives
// T = int. Adds what it finds to b[]. Returns 0 if a doesn't fit p.
static int match_type(const cl_file_t *g, const node_t *def, ctype_t p,
                      ctype_t a, binding_t *b, size_t *n) {
    int k = type_param_index(g, def, p);
    if (k >= 0) {                                    // T, T *, T **
        if (a.depth < p.depth) return 0;
        a.depth -= p.depth;
        a.is_const = 0;                              // T is never const
        if (*n < 2 * MAX_TYPE_PARAMS) {
            b[*n].k = k;
            b[*n].type = a;
            (*n)++;
        }
        return 1;
    }
    if (p.args && p.file == cl_slices && p.depth == 0 && !a.args && a.arrays) {
        a.depth--;                                   // sum(a), int a[3]: int[..]
        a.arrays = 0;
        a = slice_type(a);
    }
    if (p.args) {                                    // [T]pair *
        if (!a.args && a.base == T_NAMED) a = underlying(a);   // a typedef
        if (!a.args || a.file != p.file || a.tok != p.tok ||
            a.depth != p.depth || a.arg_count != p.arg_count) {
            return 0;
        }
        for (size_t i = 0; i < p.arg_count; i++) {
            if (!match_type(g, def, p.args[i], a.args[i], b, n)) return 0;
        }
    }
    return 1;
}

// How a type name is suggested in messages: [int]max(...), or [T]max(...)
// inside a generic (where T is the generic's own type name).
static void example_type(walker_t *w, char *buf, size_t size) {
    const node_t *item = w->f->tree->kids[w->item];
    if (w->in_generic && item->name_count) {
        const token_t *t = &w->toks[item->names[0]];
        snprintf(buf, size, "%.*s", (int)t->len, t->start);
    } else {
        snprintf(buf, size, "int");
    }
}

// Works out the types of generic def's type names (T, ...) from the
// arguments of `call`, into types[]. report: print what's wrong (else
// stay quiet). Returns 1 if every type name got a type.
//
//   real arguments first: each parameter's type is a pattern (T a,
//     T *p, [T]pair *p) matched with the argument's type; they must agree
//   then plain numbers: for a parameter T they take T if they fit
//     (max(x, 0) with uint64_t x: 0 fits); numbers alone use C's common
//     type
static int work_out(walker_t *w, const cl_file_t *owner, const node_t *def,
                    const node_t *const *args, size_t nargs, int receiver,
                    size_t err_tok, ctype_t *types, int report) {
    const cl_file_t *f = owner;                  // patterns are in its text
    const token_t *gt = owner->tokens.items;
    const node_t *func = def->kids[0];
    const token_t *gn = &gt[func->name];
    size_t count = def->name_count;
    int have[MAX_TYPE_PARAMS] = {0}, from_number[MAX_TYPE_PARAMS] = {0};
    const node_t *source[MAX_TYPE_PARAMS] = {0};
    char msg[400], xs[64], ts[64], us[64], ex[32];
    if (count > MAX_TYPE_PARAMS) return 0;
    example_type(w, ex, sizeof ex);

    for (int pass = 0; pass < 2; pass++) {
        for (size_t j = 0; j < nargs && j < func->name_count; j++) {
            const node_t *arg = args[j];
            ctype_t pat = param_type(f, func, func->names[j]);   // T, [T]pair *
            if (!uses_param(f, def, pat)) continue;
            int bare = pat.depth == 0 ? type_param_index(f, def, pat) : -1;
            size_t ntok;
            int negative;
            int number = bare >= 0 && plain_number(w, arg, &ntok, &negative);
            if (number != pass) continue;        // real ones in pass 0
            expr_text(w, arg, xs, sizeof xs);

            if (!number) {
                ctype_t a = expr_type(w, arg);
                strbuf_t pt = {0};
                type_text(pat, &pt);
                if (a.base == T_UNKNOWN && !a.name) {
                    // "T" for one type name, else "its types"
                    char what[48];
                    const token_t *t0 = &gt[def->names[0]];
                    if (count == 1) snprintf(what, sizeof what, "%.*s", (int)t0->len, t0->start);
                    else snprintf(what, sizeof what, "its types");
                    snprintf(msg, sizeof msg, "%.*s: can't work out %s from "
                             "%s (its type is not known); write which version, "
                             "like [%s]%.*s(...)", (int)gn->len, gn->start, what, xs,
                             ex, (int)gn->len, gn->start);
                    strbuf_free(&pt);
                    goto fail;
                }
                binding_t found[2 * MAX_TYPE_PARAMS];
                size_t nfound = 0;
                // x.push(5): x adapts with & or * (checked later), so its
                // *s don't need to match the parameter's
                if (receiver && j == 0) a.depth = pat.depth;
                if (!match_type(f, def, pat, a, found, &nfound)) {
                    strbuf_t at = {0};
                    type_text(a, &at);
                    snprintf(msg, sizeof msg, "%.*s: %s has type %s, but its "
                             "parameter has type %s", (int)gn->len, gn->start, xs,
                             at.data, pt.data);
                    strbuf_free(&at);
                    strbuf_free(&pt);
                    goto fail;
                }
                strbuf_free(&pt);
                for (size_t m = 0; m < nfound; m++) {
                    int k = found[m].k;
                    const token_t *tn = &gt[def->names[k]];
                    if (!have[k]) {
                        types[k] = found[m].type;
                        have[k] = 1;
                        source[k] = arg;
                    } else if (!same_c_type(types[k], found[m].type)) {
                        strbuf_t t1 = {0}, t2 = {0};
                        type_text(types[k], &t1);
                        type_text(found[m].type, &t2);
                        expr_text(w, source[k], us, sizeof us);
                        snprintf(msg, sizeof msg, "%.*s: %.*s is %s from %s but %s "
                                 "from %s; write which version, like [%s]%.*s(...)",
                                 (int)gn->len, gn->start, (int)tn->len, tn->start,
                                 t1.data, us, t2.data, xs, t2.data, (int)gn->len,
                                 gn->start);
                        strbuf_free(&t1);
                        strbuf_free(&t2);
                        goto fail;
                    }
                }
                continue;
            }

            // a plain number for a parameter T
            int k = bare;
            ctype_t natural = literal_type(&w->toks[ntok]);
            if (have[k] && !from_number[k]) {
                base_t b = arith_base(types[k]);
                // T not known here (inside a generic: T is T): it adapts
                if (b != T_UNKNOWN && number_fits(&w->toks[ntok], negative, b) == 0) {
                    const token_t *tn = &gt[def->names[k]];
                    strbuf_t t1 = {0};
                    type_text(types[k], &t1);
                    expr_text(w, source[k], us, sizeof us);
                    snprintf(ts, sizeof ts, "%s", t1.data);
                    strbuf_free(&t1);
                    snprintf(msg, sizeof msg, "%.*s: %.*s is %s (from %s), but %s "
                             "doesn't fit in it", (int)gn->len, gn->start,
                             (int)tn->len, tn->start, ts, us, xs);
                    goto fail;
                }
            } else if (!have[k]) {
                types[k] = natural;
                have[k] = 1;
                from_number[k] = 1;
                source[k] = arg;
            } else {                             // numbers only: common type
                types[k] = base_type(usual(arith_base(types[k]), natural.base));
            }
        }
    }

    for (size_t k = 0; k < count; k++) {
        // known, or a named type like T (inside a generic)
        if (have[k] && (types[k].base != T_UNKNOWN || types[k].name)) continue;
        const token_t *tn = &gt[def->names[k]];
        snprintf(msg, sizeof msg, "%.*s: %.*s can't be worked out from the "
                 "arguments; write which version, like [%s]%.*s(...)",
                 (int)gn->len, gn->start, (int)tn->len, tn->start, ex,
                 (int)gn->len, gn->start);
        goto fail;
    }
    return 1;

fail:
    if (report) error_w(w, err_tok, msg);
    return 0;
}

// A generic function's call: [int]max(a, b) or max(a, b) (or list.push,
// a module's). Sets *owner, *def and the types of its type names.
// Returns 0 if n is not one (or T can't be worked out; report: say why).
static int generic_call(walker_t *w, const node_t *n, const cl_file_t **owner,
                        const node_t **def, ctype_t *types, int report) {
    if (n->kind != NODE_CALL) return 0;
    const node_t *callee = n->kids[0];
    const token_t *toks = w->toks;

    if (callee->kind == NODE_INSTANCE) {         // [int]max: written out
        *def = generic_lookup(w->f, callee->name, 0, owner);
        if (!*def || (*def)->name_count != callee->kid_count ||
            callee->kid_count > MAX_TYPE_PARAMS) {
            return 0;
        }
        for (size_t k = 0; k < callee->kid_count; k++) {
            const node_t *t = callee->kids[k];
            types[k] = written_type(w->f, t->first, t->last + 1);
        }
        return 1;
    }
    if (callee->kind != NODE_NAME || find_var(w, &toks[callee->first])) return 0;
    *def = generic_lookup(w->f, callee->first, 0, owner);
    if (!*def) return 0;
    return work_out(w, *owner, *def, (const node_t *const *)n->kids + 1,
                    n->kid_count - 1, 0, callee->first, types, report);
}

// The return type of a generic call: T replaced by its type.
static ctype_t generic_return_type(const cl_file_t *owner, const node_t *def,
                                   const ctype_t *types) {
    const node_t *func = def->kids[0];
    return substitute_type(owner, def, types, item_type(owner, func, func->name, 1));
}

// a $f b / $f a: the function's result type (generic ones: T worked out
// from a and b).
static ctype_t op_result_type(walker_t *w, const node_t *n) {
    ctype_t xt;
    const node_t *gdef;
    const cl_file_t *fo;
    const node_t *f = op_function(w, n, &xt, &gdef, &fo);
    if (!f) return UNKNOWN_TYPE;
    if (!gdef) return item_type(fo, f, f->name, 1);
    ctype_t mt[MAX_TYPE_PARAMS];
    if (!work_out(w, fo, gdef, (const node_t *const *)n->kids, n->kid_count,
                  1, n->op, mt, 0)) {
        return UNKNOWN_TYPE;
    }
    return generic_return_type(fo, gdef, mt);
}

// The type of a standard C macro constant (its value is not seen: clc
// reads headers for their types, not their macros): INT_MAX int,
// UINT64_MAX uint64_t, SIZE_MAX size_t, NULL void *, EOF int, ... or
// UNKNOWN_TYPE.
static ctype_t macro_constant_type(const token_t *t) {
    static const struct { const char *name; base_t base; const char *std; } table[] = {
        // <limits.h> (types after C's promotions: SHRT_MAX is an int)
        {"CHAR_BIT", T_INT, NULL}, {"SCHAR_MIN", T_INT, NULL},
        {"SCHAR_MAX", T_INT, NULL}, {"UCHAR_MAX", T_INT, NULL},
        {"CHAR_MIN", T_INT, NULL}, {"CHAR_MAX", T_INT, NULL},
        {"SHRT_MIN", T_INT, NULL}, {"SHRT_MAX", T_INT, NULL},
        {"USHRT_MAX", T_INT, NULL}, {"INT_MIN", T_INT, NULL},
        {"INT_MAX", T_INT, NULL}, {"UINT_MAX", T_UINT, NULL},
        {"LONG_MIN", T_LONG, NULL}, {"LONG_MAX", T_LONG, NULL},
        {"ULONG_MAX", T_ULONG, NULL}, {"LLONG_MIN", T_LLONG, NULL},
        {"LLONG_MAX", T_LLONG, NULL}, {"ULLONG_MAX", T_ULLONG, NULL},
        // <stdint.h>: 8 and 16 bit ones are promoted to int
        {"INT8_MIN", T_INT, NULL}, {"INT8_MAX", T_INT, NULL},
        {"UINT8_MAX", T_INT, NULL}, {"INT16_MIN", T_INT, NULL},
        {"INT16_MAX", T_INT, NULL}, {"UINT16_MAX", T_INT, NULL},
        {"INT32_MIN", T_UNKNOWN, "int32_t"}, {"INT32_MAX", T_UNKNOWN, "int32_t"},
        {"UINT32_MAX", T_UNKNOWN, "uint32_t"},
        {"INT64_MIN", T_UNKNOWN, "int64_t"}, {"INT64_MAX", T_UNKNOWN, "int64_t"},
        {"UINT64_MAX", T_UNKNOWN, "uint64_t"},
        {"INTPTR_MIN", T_UNKNOWN, "intptr_t"}, {"INTPTR_MAX", T_UNKNOWN, "intptr_t"},
        {"UINTPTR_MAX", T_UNKNOWN, "uintptr_t"},
        {"INTMAX_MIN", T_UNKNOWN, "intmax_t"}, {"INTMAX_MAX", T_UNKNOWN, "intmax_t"},
        {"UINTMAX_MAX", T_UNKNOWN, "uintmax_t"},
        {"PTRDIFF_MIN", T_UNKNOWN, "ptrdiff_t"}, {"PTRDIFF_MAX", T_UNKNOWN, "ptrdiff_t"},
        {"SIZE_MAX", T_UNKNOWN, "size_t"},
        // <stdbool.h> (C11: the ints 1 and 0), <stdio.h>, <stdlib.h>
        {"true", T_INT, NULL}, {"false", T_INT, NULL}, {"EOF", T_INT, NULL},
        {"RAND_MAX", T_INT, NULL}, {"EXIT_SUCCESS", T_INT, NULL},
        {"EXIT_FAILURE", T_INT, NULL},
        // <float.h>, <math.h>
        {"FLT_MAX", T_FLOAT, NULL}, {"FLT_MIN", T_FLOAT, NULL},
        {"FLT_EPSILON", T_FLOAT, NULL}, {"DBL_MAX", T_DOUBLE, NULL},
        {"DBL_MIN", T_DOUBLE, NULL}, {"DBL_EPSILON", T_DOUBLE, NULL},
        {"INFINITY", T_FLOAT, NULL}, {"NAN", T_FLOAT, NULL},
        {"HUGE_VAL", T_DOUBLE, NULL}, {"M_PI", T_DOUBLE, NULL},
        {"M_E", T_DOUBLE, NULL},
        {"NULL", T_VOID, NULL},                      // (void *)0
    };
    for (size_t i = 0; i < sizeof table / sizeof table[0]; i++) {
        if (!tok_is(t, table[i].name)) continue;
        if (table[i].std) {
            token_t name = *t;
            name.start = table[i].std;
            name.len = strlen(table[i].std);
            return std_type(&name);
        }
        ctype_t r = base_type(table[i].base);
        if (table[i].base == T_VOID) r.depth = 1;    // NULL
        return r;
    }
    return UNKNOWN_TYPE;
}

// The type of expression n, if it can be worked out (UNKNOWN_TYPE if not).
static void type_texts(const ctype_t *types, size_t n, char **texts);

// The type of [int]max used as a value (a pointer to that version), or
// unknown.
static ctype_t version_function_type(walker_t *w, const node_t *n) {
    const cl_file_t *owner;
    const node_t *def = generic_lookup(w->f, n->name, 0, &owner);
    if (!def || def->name_count != n->kid_count || n->kid_count > MAX_TYPE_PARAMS) {
        return UNKNOWN_TYPE;
    }
    const node_t *func = def->kids[0];
    if (func->kind != NODE_FUNC) return UNKNOWN_TYPE;
    ctype_t types[MAX_TYPE_PARAMS];
    char *texts[MAX_TYPE_PARAMS];
    for (size_t k = 0; k < n->kid_count; k++) {
        const node_t *t = n->kids[k];
        types[k] = written_type(w->f, t->first, t->last + 1);
    }
    type_texts(types, n->kid_count, texts);
    subst_file = owner;
    subst_def = def;
    subst_texts = texts;
    ctype_t t = function_type(owner, func, func->name);
    subst_file = NULL;
    subst_def = NULL;
    subst_texts = NULL;
    for (size_t k = 0; k < n->kid_count; k++) free(texts[k]);
    return t;
}

static ctype_t expr_type(walker_t *w, const node_t *n) {
    const token_t *toks = w->toks;
    ctype_t t = UNKNOWN_TYPE;

    switch (n->kind) {
    case NODE_NUMBER:
    case NODE_CHAR:
    case NODE_STRING:
        return literal_type(&toks[n->first]);
    case NODE_SIZEOF:                                // sizeof x: size_t
        return std_type_of(STD_SIZE_T);
    case NODE_NAME: {
        const var_t *v = find_var(w, &toks[n->first]);
        if (v) return v->type;
        const cl_file_t *m;
        const node_t *item;
        size_t name;
        if (module_item(w->f, n->first, &m, &item, &name) ||
            plain_item(w->f, n->first, &m, &item, &name)) {   // a global
            ctype_t g = item_type(m, item, name, 0);
            if (g.base == T_UNKNOWN && !g.name) g = function_type(m, item, name);
            return g;                            // show: void (*)(int)
        }
        if (is_enum_constant(w->f, n->first)) {
            ctype_t e = UNKNOWN_TYPE;            // enum constants are int
            e.base = T_INT;
            return e;
        }
        return macro_constant_type(&toks[n->first]);   // UINT64_MAX, NULL
    }
    case NODE_PAREN:
        return expr_type(w, n->kids[0]);
    case NODE_INSTANCE:                              // [int]max as a value
        return version_function_type(w, n);
    case NODE_CALL: {
        const node_t *callee = n->kids[0];
        const node_t *def;
        const cl_file_t *gowner;
        ctype_t gtypes[MAX_TYPE_PARAMS];
        if (generic_call(w, n, &gowner, &def, gtypes, 0)) {   // max(a, b)
            return generic_return_type(gowner, def, gtypes);
        }
        ctype_t xt;
        const node_t *mdef;
        const cl_file_t *mo;
        const node_t *method = method_of(w, callee, &xt, &mdef, &mo);
        if (method && mdef) {                        // nums.push(5): generic
            ctype_t mt[MAX_TYPE_PARAMS];
            const node_t *margs[64];
            size_t na = 0;
            margs[na++] = callee->kids[0];
            for (size_t i = 1; i < n->kid_count && na < 64; i++) margs[na++] = n->kids[i];
            if (!work_out(w, mo, mdef, margs, na, 1, callee->name, mt, 0)) return t;
            return generic_return_type(mo, mdef, mt);
        }
        if (method) return item_type(mo, method, method->name, 1);

        if (callee->kind != NODE_NAME) return t;
        if (find_var(w, &toks[callee->first])) return t;   // a function pointer
        const cl_file_t *m;
        const node_t *item;
        size_t name;
        if (module_item(w->f, callee->first, &m, &item, &name)) {
            return item_type(m, item, name, 1);
        }
        if (plain_item(w->f, callee->first, &m, &item, &name)) {
            return item_type(m, item, name, 1);  // a function in f or a header
        }
        return t;
    }
    case NODE_MEMBER: {
        ctype_t x = expr_type(w, n->kids[0]);
        int arrow = is_punct(&toks[n->op], "->");
        // p->x and p.x (p a pointer), or s.x
        if (arrow ? x.depth != 1 : x.depth > 1) return t;
        x.depth = 0;
        return field_type(x, &toks[n->name]);
    }
    case NODE_INDEX:
        t = expr_type(w, n->kids[0]);
        if (is_slice(t)) return t.args[0];           // s[i]
        if (t.depth == 0) return UNKNOWN_TYPE;
        t.depth--;
        if (t.arrays) t.arrays--;
        return t;
    case NODE_SLICE:                                 // a[2..5]: elem[..]
        t = expr_type(w, n->kids[0]);
        if (is_slice(t)) return t;
        if (t.depth == 0 || t.arrays > 1) return UNKNOWN_TYPE;
        t.depth--;
        t.arrays = 0;
        return slice_type(t);
    case NODE_UNARY:
        if (toks[n->op].kind == TOK_OPNAME) {          // $lsb a
            return op_result_type(w, n);
        }
        t = expr_type(w, n->kids[0]);
        // &show and *show are still the function
        if (t.base == T_FUNC && (is_punct(&toks[n->op], "*") || is_punct(&toks[n->op], "&"))) {
            return t;
        }
        if (is_punct(&toks[n->op], "*")) {
            if (t.depth == 0) return UNKNOWN_TYPE;
            t.depth--;
            if (t.arrays) t.arrays--;
            return t;
        }
        if (is_punct(&toks[n->op], "&")) {
            t.depth++;
            t.arrays = 0;
            return t;
        }
        if (is_punct(&toks[n->op], "!")) return base_type(T_INT);
        if (is_punct(&toks[n->op], "++") || is_punct(&toks[n->op], "--")) return t;
        {
            // + - ~ : promoted (~ only for integers)
            base_t b = arith_base(t);
            if (is_punct(&toks[n->op], "~") && !is_integer(b)) return UNKNOWN_TYPE;
            return keep_name(promote(b), t, UNKNOWN_TYPE);
        }
    case NODE_POSTFIX:                               // x++  x--
        return expr_type(w, n->kids[0]);
    case NODE_CAST:
    case NODE_COMPOUND: {
        const node_t *type = n->kids[0];
        return written_type(w->f, type->first, type->last + 1);
    }
    case NODE_TERNARY: {
        // c ? a : b: the common type of a and b
        ctype_t a = expr_type(w, n->kids[1]);
        ctype_t b = expr_type(w, n->kids[2]);
        base_t ab = arith_base(a), bb = arith_base(b);
        if (ab != T_UNKNOWN && bb != T_UNKNOWN) return keep_name(usual(ab, bb), a, b);
        if (same_whole_type(a, b)) return a;
        if (a.depth && is_zero(w, n->kids[2])) return a;   // p ? q : 0
        if (b.depth && is_zero(w, n->kids[1])) return b;
        return UNKNOWN_TYPE;
    }
    case NODE_BINARY: {
        const token_t *op = &toks[n->op];
        if (op->kind == TOK_OPNAME) {                  // a $set b
            return op_result_type(w, n);
        }
        if (is_punct(op, ",")) return expr_type(w, n->kids[1]);
        if (op->len >= 1 && op->start[op->len - 1] == '=' &&
            !is_punct(op, "==") && !is_punct(op, "!=") &&
            !is_punct(op, "<=") && !is_punct(op, ">=")) {
            return expr_type(w, n->kids[0]);        // = += <<<= ...
        }
        if (is_punct(op, "<<<") || is_punct(op, ">>>")) {
            return expr_type(w, n->kids[0]);        // rotate keeps the type
        }
        return binary_type(w, n, op);
    }
    default:
        return t;
    }
}

// Does n name a place in memory (so & can be taken)?
static int has_address(const walker_t *w, const node_t *n) {
    switch (n->kind) {
    case NODE_NAME:
    case NODE_INDEX:
    case NODE_MEMBER:
    case NODE_COMPOUND:
        return 1;
    case NODE_UNARY:
        return is_punct(&w->toks[n->op], "*");
    case NODE_PAREN:
        return has_address(w, n->kids[0]);
    default:
        return 0;
    }
}

// ------------------------------------------------------------------
// Rewriting x.name(args)
// ------------------------------------------------------------------

static const char *tok_text(walker_t *w, size_t i, size_t *len) {
    if (w->f->replace[i]) {
        *len = strlen(w->f->replace[i]);
        return w->f->replace[i];
    }
    *len = w->toks[i].len;
    return w->toks[i].start;
}

// Token i is written as  before + (its current text) + after.
static void wrap_token(walker_t *w, size_t i, const char *before,
                       const char *after) {
    size_t len;
    const char *text = tok_text(w, i, &len);
    strbuf_t b = {0};
    strbuf_add_str(&b, before);
    strbuf_add(&b, text, len);
    strbuf_add_str(&b, after);
    free(w->f->replace[i]);
    w->f->replace[i] = b.data;
}

static void set_token(walker_t *w, size_t i, const char *text) {
    strbuf_t b = {0};
    strbuf_add_str(&b, text);
    if (!b.data) strbuf_add(&b, "", 0);
    free(w->f->replace[i]);
    w->f->replace[i] = b.data;
}

// Prints the tokens first..last into a short text for messages.
static void expr_text(walker_t *w, const node_t *n, char *buf, size_t size) {
    size_t used = 0;
    buf[0] = '\0';
    for (size_t i = n->first; i <= n->last && used + 1 < size; i++) {
        const token_t *t = &w->toks[i];
        // a space where the source has one: "b $with 1", not "b$with1"
        const token_t *prev = i > n->first ? &w->toks[i - 1] : NULL;
        const char *sep = prev && t->start > prev->start + prev->len ? " " : "";
        int k = snprintf(buf + used, size - used, "%s%.*s", sep, (int)t->len,
                         t->start);
        if (k < 0) break;
        used += (size_t)k;
    }
    if (used + 1 >= size && size > 4) strcpy(buf + size - 4, "...");
}

// The start of a call to module function func (named nt, in module m)
// with x (of type xt) as its first argument: checks the first
// parameter's type, adds & or * as needed, and writes
// "cl_module_m_name(" + &/* + x on x's tokens. `use` is how the call
// looks in the source, for messages ("b.set(...)", "b $set ...").
// Returns 0 on error.
static int start_call_2(walker_t *w, const cl_file_t *m, const char *cname,
                        ctype_t pt, const token_t *nt, const node_t *x, ctype_t xt,
                        size_t err_tok, const char *use, const node_t *inner_def,
                        const cl_file_t *inner_owner, char **inner_texts,
                        size_t inner_count);

// (call_target's version info for a generic inside a generic is taken out
// of w here, so an error on the way can't leave it behind)
static int start_call(walker_t *w, const cl_file_t *m, const char *cname,
                      ctype_t pt, const token_t *nt, const node_t *x, ctype_t xt,
                      size_t err_tok, const char *use) {
    if (!cname) cname = "";              // (inside a generic: per version)
    const node_t *inner_def = w->inner_def;
    const cl_file_t *inner_owner = w->inner_owner;
    char *texts[16];
    size_t count = w->inner_count;
    for (size_t k = 0; k < count; k++) texts[k] = w->inner_texts[k];
    w->inner_def = NULL;
    w->inner_count = 0;
    int ok = start_call_2(w, m, cname, pt, nt, x, xt, err_tok, use, inner_def,
                          inner_owner, texts, count);
    for (size_t k = 0; k < count; k++) free(texts[k]);
    return ok;
}

static int start_call_2(walker_t *w, const cl_file_t *m, const char *cname,
                        ctype_t pt, const token_t *nt, const node_t *x, ctype_t xt,
                        size_t err_tok, const char *use, const node_t *inner_def,
                        const cl_file_t *inner_owner, char **inner_texts,
                        size_t inner_count) {
    const token_t *type_name = &m->tokens.items[xt.tok];
    char xs[64];
    char msg[400];
    expr_text(w, x, xs, sizeof xs);

    // The function's first parameter must be the same type.
    if (!same_type(pt, xt)) {
        snprintf(msg, sizeof msg, "%.*s's first parameter is not a %s.%.*s, "
                 "so it can't be used as %s", (int)nt->len, nt->start,
                 m->module, (int)type_name->len, type_name->start, use);
        error_w(w, err_tok, msg);
        return 0;
    }

    // Pointers: & or * to go from x to the parameter.
    int diff = pt.depth - xt.depth;
    if (diff > 1) {
        snprintf(msg, sizeof msg, "%.*s needs %d more * than %s has; only "
                 "one & can be added", (int)nt->len, nt->start, diff, xs);
        error_w(w, err_tok, msg);
        return 0;
    }
    if (diff == 1 && !has_address(w, x)) {
        snprintf(msg, sizeof msg, "%.*s needs a pointer, but %s is a value "
                 "with no address (store it in a variable first)",
                 (int)nt->len, nt->start, xs);
        error_w(w, err_tok, msg);
        return 0;
    }

    // cl_module_m_set(&x   (x in ( ) when * or & is added to more than a
    // name)
    strbuf_t before = {0};
    strbuf_add_str(&before, cname);
    strbuf_add_str(&before, "(");
    if (diff == 1) strbuf_add_str(&before, "&");
    for (int i = diff; i < 0; i++) strbuf_add_str(&before, "*");
    int wrap = diff != 0 && x->kind != NODE_NAME && x->kind != NODE_PAREN;
    if (wrap) strbuf_add_str(&before, "(");

    if (inner_def) {
        // inside a generic: x's first token becomes, in each version,
        // the version's name + "(&" + x
        size_t len;
        const char *text = tok_text(w, x->first, &len);
        strbuf_t suffix = {0};
        strbuf_add_str(&suffix, before.data + strlen(cname));
        strbuf_add(&suffix, text, len);
        generic_inner_use(w->f, w->f->tree->kids[w->item], x->first, x->first, 1,
                          inner_owner, inner_def, inner_texts, inner_count);
        generic_inner_suffix(w->f, suffix.data);
        strbuf_free(&suffix);
    } else {
        wrap_token(w, x->first, before.data, "");
    }
    if (wrap) wrap_token(w, x->last, "", ")");
    strbuf_free(&before);
    return 1;
}

// The C name to call and its first parameter's type, for module function
// func (of module m) called on x: cl_module_m_set; for a generic one the
// version for the types worked out from x and the other arguments
// (cl_module_list_push__int). Returns 0 on error (after saying why).
static int call_target(walker_t *w, const cl_file_t *m, const node_t *func,
                       const node_t *gdef, const token_t *nt,
                       const node_t *const *args, size_t nargs, size_t err_tok,
                       strbuf_t *cname, ctype_t *pt) {
    if (!gdef) {
        strbuf_add_str(cname, "cl_module_");
        strbuf_add_str(cname, m->c_module);
        strbuf_add_str(cname, "_");
        strbuf_add(cname, nt->start, nt->len);
        *pt = param_type(m, func, func->names[0]);
        return 1;
    }
    ctype_t types[MAX_TYPE_PARAMS];
    if (!work_out(w, m, gdef, args, nargs, 1, err_tok, types, 1)) return 0;
    char *texts[MAX_TYPE_PARAMS];
    type_texts(types, gdef->name_count, texts);
    if (w->in_generic) {
        // its version depends on the outer generic's T: start_call writes
        // it per version (texts like "T")
        w->inner_def = gdef;
        w->inner_owner = m;
        w->inner_count = gdef->name_count < 16 ? gdef->name_count : 16;
        for (size_t k = 0; k < gdef->name_count; k++) {
            if (k < 16) w->inner_texts[k] = texts[k];
            else free(texts[k]);
        }
        *pt = substitute_type(m, gdef, types, param_type(m, func, func->names[0]));
        return 1;
    }
    strbuf_add_str(cname, generic_version(w->f, m, gdef, texts, w->item));
    for (size_t k = 0; k < gdef->name_count; k++) free(texts[k]);
    *pt = substitute_type(m, gdef, types, param_type(m, func, func->names[0]));
    return 1;
}

// ------------------------------------------------------------------
// Default parameter values: int f(int a, int b = 2), then f(1) is f(1, 2)
// ------------------------------------------------------------------

// The function (or its declaration) named like t that has default values,
// in g's module (g, or any file of a folder module). Sets *owner.
static const node_t *defaults_in(const cl_file_t *g, const token_t *t,
                                 const cl_file_t **owner) {
    for (size_t p = 0; p < part_count(g); p++) {
        const cl_file_t *h = part_of(g, p);
        if (!h->tree) continue;
        for (size_t i = 0; i < h->tree->kid_count; i++) {
            const node_t *n = h->tree->kids[i];
            if (!n->defaults) continue;
            size_t name = n->kind == NODE_FUNC ? n->name : n->defaults_for;
            if (name != NO_TOKEN && same_text(&h->tokens.items[name], t)) {
                *owner = h;
                return n;
            }
        }
    }
    return NULL;
}

// The declaration with default values of the function called as callee
// (make, vec.make, or a module name), or NULL. Sets *owner.
static const node_t *call_defaults(walker_t *w, const node_t *callee,
                                   const cl_file_t **owner) {
    if (callee->kind != NODE_NAME) return NULL;
    size_t i = callee->first;
    const token_t *t = &w->toks[i];
    if (find_var(w, t)) return NULL;                 // a function pointer
    const char *dot = memchr(t->start, '.', t->len);
    if (dot) {                                       // vec.make
        size_t plen = (size_t)(dot - t->start);
        token_t rest = *t;
        rest.start = dot + 1;
        rest.len = t->len - plen - 1;
        for (size_t k = 0; k < w->f->imp_count; k++) {
            const char *p = w->f->imp_prefixes[k];
            if (p && strlen(p) == plen && memcmp(p, t->start, plen) == 0) {
                return defaults_in(w->f->imp_modules[k], &rest, owner);
            }
        }
        return NULL;
    }
    const char *c = module_c_name(w->f, i);
    if (c) {                                         // a module's name
        for (size_t k = 0; k < seen_count(w->f); k++) {
            const cl_file_t *g = seen_file(w->f, k);
            if (!g->module || !is_c_name(c, g->c_module, t)) continue;
            const node_t *d = defaults_in(g, t, owner);
            if (d) return d;
        }
        return NULL;
    }
    return defaults_in(w->f, t, owner);              // a C function here
}

// The C text of default value d (in file g): its tokens with g's C names.
// In a generic's default (gdef), its type names are written as texts
// (T -> int); *uses_type is set then.
static void default_text(const cl_file_t *g, const node_t *d,
                         const node_t *gdef, char *const *texts, strbuf_t *b,
                         int *uses_type) {
    const token_t *toks = g->tokens.items;
    for (size_t t = d->first; t <= d->last; t++) {
        const char *r = g->replace ? g->replace[t] : NULL;
        for (size_t k = 0; gdef && toks[t].kind == TOK_NAME && k < gdef->name_count; k++) {
            if (same_text(&toks[t], &toks[gdef->names[k]])) {
                r = texts[k];                        // T -> int
                *uses_type = 1;
            }
        }
        if (r && !*r) continue;
        if (t > d->first && toks[t].start > toks[t - 1].start + toks[t - 1].len) {
            strbuf_add_str(b, " ");
        }
        if (r) strbuf_add_str(b, r);
        else strbuf_add(b, toks[t].start, toks[t].len);
    }
}

// The missing arguments of a call with nargs arguments to the function
// (or declaration) d with default values, in file g: ", 2, 3" into out
// (nothing if none is missing). For a generic (gdef), gtypes are its
// types. err_tok: where to report. Returns 0 on error.
static int defaults_text(walker_t *w, const node_t *d, const cl_file_t *g,
                         const node_t *gdef, const ctype_t *gtypes,
                         size_t nargs, size_t err_tok, strbuf_t *out) {
    if (nargs >= d->param_count) return 1;
    char *texts[MAX_TYPE_PARAMS];
    if (gdef) type_texts(gtypes, gdef->name_count, texts);
    int ok = 1, uses_type = 0;
    const token_t *name = &w->toks[err_tok];
    char msg[300];
    for (size_t k = nargs; k < d->param_count; k++) {
        if (!d->defaults[k]) {
            size_t need = 0;                 // the parameters with no default
            while (need < d->param_count && !d->defaults[need]) need++;
            snprintf(msg, sizeof msg, "%.*s needs at least %zu argument%s, "
                     "but this call has %zu", (int)name->len, name->start,
                     need, need == 1 ? "" : "s", nargs);
            error_w(w, err_tok, msg);
            ok = 0;
            break;
        }
        if (k > 0) strbuf_add_str(out, ", ");
        default_text(g, d->defaults[k], gdef, texts, out, &uses_type);
    }
    // (inside a generic its T is written in the outer generic's names,
    // like (T)100; each version's copy writes its own type there)
    (void)uses_type;
    if (gdef) {
        for (size_t k = 0; k < gdef->name_count; k++) free(texts[k]);
    }
    return ok;
}

// f(1) with  int f(int a, int b = 2, int c = 3)  ->  f(1, 2, 3)
// (also [int]clamp(5) and clamp(5): T worked out from the arguments)
static void fill_defaults(walker_t *w, const node_t *call) {
    const node_t *callee = call->kids[0];
    const cl_file_t *g;
    const node_t *gdef = NULL, *d;
    ctype_t types[MAX_TYPE_PARAMS];
    if (generic_call(w, call, &g, &gdef, types, 0)) {
        d = gdef->kids[0];
    } else {
        gdef = NULL;
        d = call_defaults(w, callee, &g);
    }
    if (!d || !d->defaults) return;
    size_t name = callee->kind == NODE_INSTANCE ? callee->name : callee->first;
    strbuf_t b = {0};
    if (defaults_text(w, d, g, gdef, types, call->kid_count - 1, name, &b) && b.len) {
        wrap_token(w, call->last, b.data, "");       // before the )
    }
    strbuf_free(&b);
}

// x.set(3)  ->  cl_module_m_set(&x, 3)
static void receiver_call(walker_t *w, const node_t *call) {
    const node_t *callee = call->kids[0];
    ctype_t xt;
    const node_t *gdef;
    const cl_file_t *fo;                       // the file with the function
    const node_t *func = method_of(w, callee, &xt, &gdef, &fo);
    if (!func) return;                         // plain C

    const node_t *x = callee->kids[0];
    const cl_file_t *m = xt.file;
    size_t name = callee->name;
    const token_t *nt = &w->toks[name];
    const token_t *type_name = &m->tokens.items[xt.tok];
    int arrow = is_punct(&w->toks[callee->op], "->");
    char xs[64];
    char msg[400];
    expr_text(w, x, xs, sizeof xs);

    if (!same_module(m, w->f) && module_is_private(m, nt)) {
        snprintf(msg, sizeof msg, "%s.%.*s(): '%.*s' is private to module %s "
                 "(it's static)", xs, (int)nt->len, nt->start, (int)nt->len,
                 nt->start, m->module);
        error_w(w, name, msg);
        return;
    }
    if (has_field(xt, nt)) {
        snprintf(msg, sizeof msg, "%s.%.*s is both a field of %s.%.*s and a "
                 "function in module %s; rename one", xs, (int)nt->len,
                 nt->start, m->module, (int)type_name->len, type_name->start,
                 m->module);
        error_w(w, name, msg);
        return;
    }
    if (arrow && xt.depth == 0) {
        snprintf(msg, sizeof msg, "%s is not a pointer; write %s.%.*s", xs, xs,
                 (int)nt->len, nt->start);
        error_w(w, callee->op, msg);
        return;
    }
    if (func->name_count == 0) {
        snprintf(msg, sizeof msg, "%.*s has no parameters, so it can't be "
                 "used as %s.%.*s()", (int)nt->len, nt->start, xs,
                 (int)nt->len, nt->start);
        error_w(w, name, msg);
        return;
    }

    char use[160];
    snprintf(use, sizeof use, "%s.%.*s(...)", xs, (int)nt->len, nt->start);
    const node_t *args[64];
    size_t nargs = 0;
    args[nargs++] = x;
    for (size_t i = 1; i < call->kid_count && nargs < 64; i++) args[nargs++] = call->kids[i];
    strbuf_t cname = {0};
    ctype_t pt;
    int ok = call_target(w, fo, func, gdef, nt, args, nargs, name, &cname, &pt) &&
             start_call(w, m, cname.data, pt, nt, x, xt, name, use);
    strbuf_free(&cname);
    if (!ok) return;

    set_token(w, callee->op, "");                         // .
    set_token(w, name, "");                               // set
    set_token(w, callee->last + 1, call->kid_count > 1 ? ", " : "");   // (

    // default values: v.reserve() with reserve(t *v, size_t n = 8)
    const cl_file_t *dg = fo;
    const node_t *d = gdef ? gdef->kids[0] : defaults_in(m, nt, &dg);
    ctype_t types[MAX_TYPE_PARAMS];
    if (!d || !d->defaults) return;
    if (gdef && !work_out(w, fo, gdef, args, nargs, 1, name, types, 0)) return;
    strbuf_t b = {0};
    if (defaults_text(w, d, dg, gdef, types, nargs, name, &b) && b.len) {
        wrap_token(w, call->last, b.data, "");           // before the )
    }
    strbuf_free(&b);
}

// a $set b  ->  cl_module_m_set(a, b)      $lsb a  ->  cl_module_m_lsb(a)
// m is the module of a's type. Unlike x.name(), there is no plain C
// meaning to fall back to, so anything that doesn't fit is an error.
static void operator_call(walker_t *w, const node_t *n) {
    int binary = n->kind == NODE_BINARY;
    const token_t *op = &w->toks[n->op];
    token_t fn = op_name(op);
    const node_t *x = n->kids[0];
    ctype_t xt = expr_type(w, x);
    char xs[64];
    char use[160];
    char msg[400];
    expr_text(w, x, xs, sizeof xs);
    if (binary) {
        snprintf(use, sizeof use, "%s %.*s ...", xs, (int)op->len, op->start);
    } else {
        snprintf(use, sizeof use, "%.*s %s", (int)op->len, op->start, xs);
    }

    if (!is_module_type(xt)) {
        if (xt.base == T_UNKNOWN && !xt.name) {
            snprintf(msg, sizeof msg, "%.*s: the %s must have a module type "
                     "(like bitset.t), but the type of %s is not known",
                     (int)op->len, op->start, binary ? "left side" : "value", xs);
        } else {
            strbuf_t tt = {0};
            type_text(xt, &tt);
            snprintf(msg, sizeof msg, "%.*s: the %s must have a module type "
                     "(like bitset.t), but %s has type %s", (int)op->len,
                     op->start, binary ? "left side" : "value", xs, tt.data);
            strbuf_free(&tt);
        }
        error_w(w, n->op, msg);
        return;
    }
    const cl_file_t *m = xt.file;
    const node_t *gdef;
    const cl_file_t *fo;                       // the file with the function
    const node_t *func = module_function(&xt, &fn, &gdef, &fo);
    if (func) m = xt.file;                     // (a typedef's type's module)
    if (!func) {
        snprintf(msg, sizeof msg, "module %s has no function '%.*s' (for %s)",
                 m->module, (int)fn.len, fn.start, use);
        error_w(w, n->op, msg);
        return;
    }
    if (!same_module(m, w->f) && module_is_private(m, &fn)) {
        snprintf(msg, sizeof msg, "'%.*s' is private to module %s (it's "
                 "static), so it can't be used for %s", (int)fn.len, fn.start,
                 m->module, use);
        error_w(w, n->op, msg);
        return;
    }
    size_t need = binary ? 2 : 1;
    // more parameters are fine if they have default values ($lsb x with
    // lsb(t x, int from = 0))
    const cl_file_t *dg = fo;
    const node_t *d = gdef ? gdef->kids[0] : defaults_in(m, &fn, &dg);
    if (d && !d->defaults) d = NULL;
    int fits = func->name_count == need;
    if (d && d->param_count > need) {
        fits = 1;
        for (size_t k = need; k < d->param_count; k++) {
            if (!d->defaults[k]) fits = 0;
        }
    }
    if (!fits) {
        snprintf(msg, sizeof msg, "%.*s has %zu parameter%s, but %s needs a "
                 "function with %zu (%s)", (int)fn.len, fn.start,
                 func->name_count, func->name_count == 1 ? "" : "s",
                 binary ? "an operator between two values" : "a prefix operator",
                 need, binary ? "a $f b" : "$f a");
        error_w(w, n->op, msg);
        return;
    }

    strbuf_t cname = {0};
    ctype_t pt;
    int ok = call_target(w, fo, func, gdef, &fn, (const node_t *const *)n->kids,
                         n->kid_count, n->op, &cname, &pt) &&
             start_call(w, m, cname.data, pt, &fn, x, xt, n->op, use);
    strbuf_free(&cname);
    if (!ok) return;
    strbuf_t end = {0};                     // the default values, then )
    if (d) {
        ctype_t types[MAX_TYPE_PARAMS];
        if (gdef && !work_out(w, fo, gdef, (const node_t *const *)n->kids,
                              n->kid_count, 1, n->op, types, 0)) {
            return;
        }
        if (!defaults_text(w, d, dg, gdef, types, need, n->op, &end)) {
            strbuf_free(&end);
            return;
        }
    }
    strbuf_add_str(&end, ")");
    if (binary) {
        set_token(w, n->op, ",");                         // $set -> ,
        wrap_token(w, n->kids[1]->last, "", end.data);
    } else {
        set_token(w, n->op, "");                          // $lsb (now before a)
        wrap_token(w, x->last, "", end.data);
    }
    strbuf_free(&end);
}

// p.x  ->  p->x  when p is a pointer: "." goes through one pointer.
static void dot_on_pointer(walker_t *w, const node_t *n) {
    if (!is_punct(&w->toks[n->op], ".")) return;
    const node_t *x = n->kids[0];
    // bitset.x is a module name, not a field
    if (x->kind == NODE_NAME && memchr(w->toks[x->first].start, '.',
                                       w->toks[x->first].len)) {
        return;
    }
    ctype_t t = expr_type(w, x);
    if (t.depth == 1) {
        set_token(w, n->op, "->");
    } else if (t.depth > 1) {
        char xs[64];
        char msg[300];
        expr_text(w, x, xs, sizeof xs);
        const token_t *f = &w->toks[n->name];
        snprintf(msg, sizeof msg, "%s is a pointer to a pointer; . only goes "
                 "through one pointer (write (*%s).%.*s)", xs, xs,
                 (int)f->len, f->start);
        error_w(w, n->op, msg);
    }
}

// The C texts of types (how a version's types are written): "int",
// "char *", "T" inside a generic. Free them with free().
static void type_texts(const ctype_t *types, size_t n, char **texts) {
    for (size_t k = 0; k < n; k++) {
        strbuf_t b = {0};
        type_c_spelling(types[k], &b);
        texts[k] = b.data;
    }
}

// max(a, b)  ->  max__int(a, b): T worked out from the arguments.
static void generic_call_rewrite(walker_t *w, const node_t *n) {
    const node_t *callee = n->kids[0];
    if (callee->kind != NODE_NAME || find_var(w, &w->toks[callee->first])) return;
    const cl_file_t *owner;
    const node_t *def = generic_lookup(w->f, callee->first, 0, &owner);
    if (!def) return;
    ctype_t types[MAX_TYPE_PARAMS];
    if (!generic_call(w, n, &owner, &def, types, 1)) return;

    char *texts[MAX_TYPE_PARAMS];
    type_texts(types, def->name_count, texts);      // inside a generic: "T"
    if (w->in_generic) {
        // max(a, b) inside a generic: made per version (generic_expand)
        generic_inner_use(w->f, w->f->tree->kids[w->item], callee->first,
                          callee->first, 1, owner, def, texts, def->name_count);
    } else {
        const char *cname = generic_version(w->f, owner, def, texts, w->item);
        set_token(w, callee->first, cname);
    }
    for (size_t k = 0; k < def->name_count; k++) free(texts[k]);
}

// The start of the part of declaration d (after a , at depth 0) that
// holds token `name`.
static size_t part_start(const token_t *toks, const node_t *d, size_t name) {
    size_t first, end;
    if (find_part(toks, d->first, d->last, name, 0, &first, &end)) return first;
    return d->first;
}

// ------------------------------------------------------------------
// Slices: s[i], a[lo..hi], an array or a string where a slice is wanted
// ------------------------------------------------------------------

// ", __FILE__, __LINE__" with -checks (where it went wrong), else "".
static const char *check_args(void) {
    return cl_checks ? ", __FILE__, __LINE__" : "";
}

// Tokens first..last as they will be written (spaces as in the source).
static void range_c_text(walker_t *w, size_t first, size_t last, strbuf_t *b) {
    for (size_t i = first; i <= last; i++) {
        if (w->f->hidden && w->f->hidden[i]) continue;
        const token_t *prev = &w->toks[i - (i > first)];
        if (i > first && w->toks[i].start > prev->start + prev->len) strbuf_add_str(b, " ");
        size_t len;
        const char *t = tok_text(w, i, &len);
        strbuf_add(b, t, len);
    }
}

// Token tok becomes  NAME( + its text, NAME the version of slice helper
// `helper` (slice_of, slice_part, slice_at) for element type elem (in a
// generic: per version).
static void slice_helper_at(walker_t *w, const char *helper, ctype_t elem, size_t tok) {
    const node_t *def = slice_generic(helper);
    char *texts[1];
    strbuf_t et = {0};
    if (elem.is_const) strbuf_add_str(&et, "const ");
    type_c_spelling(elem, &et);
    texts[0] = et.data;
    size_t len;
    const char *text = tok_text(w, tok, &len);
    strbuf_t suffix = {0};
    strbuf_add_str(&suffix, "(");
    strbuf_add(&suffix, text, len);
    if (w->in_generic) {
        generic_inner_use(w->f, w->f->tree->kids[w->item], tok, tok, 1, cl_slices,
                          def, texts, 1);
        generic_inner_suffix(w->f, suffix.data);
    } else {
        const char *name = generic_version(w->f, cl_slices, def, texts, w->item);
        strbuf_t b = {0};
        strbuf_add_str(&b, name);
        strbuf_add(&b, suffix.data, suffix.len);
        free(w->f->replace[tok]);
        w->f->replace[tok] = b.data;
    }
    strbuf_free(&suffix);
    free(texts[0]);
}

// s[i] with s a slice: s.ptr[i], with -checks slice_at__int(s, i, ...)[0].
static void slice_index_rewrite(walker_t *w, const node_t *n) {
    const node_t *base = n->kids[0];
    ctype_t bt = expr_type(w, base);
    if (!is_slice(bt)) return;
    size_t open = base->last + 1;
    if (!cl_checks) {
        wrap_token(w, open, ".ptr", "");
        return;
    }
    strbuf_t end = {0};
    strbuf_add_str(&end, check_args());
    strbuf_add_str(&end, ")[0]");
    set_token(w, open, ", ");
    set_token(w, n->last, end.data);
    strbuf_free(&end);
    slice_helper_at(w, "slice_at", bt.args[0], base->first);
}

// a[lo..hi]: slice_of__int(a, sizeof(a) / sizeof(a)[0], lo, hi) for an
// array (SIZE_MAX as the size of a pointer's, and for a left out hi);
// s[lo..hi] of a slice: slice_part__int(s, lo, hi).
static void slice_rewrite(walker_t *w, const node_t *n) {
    const node_t *base = n->kids[0];
    const node_t *hi = NULL;
    int has_lo = !is_punct(&w->toks[n->name + 1], "..");
    if (n->kid_count > 1 + (size_t)has_lo) hi = n->kids[1 + has_lo];
    ctype_t bt = expr_type(w, base);
    char xs[64], msg[256];
    expr_text(w, base, xs, sizeof xs);

    const char *helper;
    ctype_t elem;
    strbuf_t open = {0};
    strbuf_add_str(&open, ", ");
    if (is_slice(bt)) {
        helper = "slice_part";
        elem = bt.args[0];
    } else if (bt.depth >= 1 && bt.arrays <= 1 && (bt.base != T_UNKNOWN || bt.name)) {
        helper = "slice_of";
        elem = bt;
        elem.depth--;
        elem.arrays = 0;
        if (bt.arrays) {                                     // int a[3]
            strbuf_t b = {0};
            range_c_text(w, base->first, base->last, &b);
            strbuf_add_str(&open, "sizeof(");
            strbuf_add_str(&open, b.data);
            if (base->kind == NODE_STRING) {
                strbuf_add_str(&open, ") - 1, ");            // "abc": 3, no '\0'
            } else {
                strbuf_add_str(&open, ") / sizeof(");
                strbuf_add_str(&open, b.data);
                strbuf_add_str(&open, ")[0], ");
            }
            strbuf_free(&b);
        } else if (!hi) {
            snprintf(msg, sizeof msg, "%s is a pointer: write where the slice "
                     "ends, like %s[2..n]", xs, xs);
            error_w(w, n->last, msg);
            strbuf_free(&open);
            return;
        } else {
            strbuf_add_str(&open, "SIZE_MAX, ");             // a pointer: no size
        }
    } else {
        if (bt.arrays > 1) {
            snprintf(msg, sizeof msg, "a slice of an array of arrays (%s) is not "
                     "supported yet", xs);
        } else if (bt.base == T_UNKNOWN && !bt.name) {
            snprintf(msg, sizeof msg, "can't make a slice of %s: its type is not "
                     "known", xs);
        } else {
            strbuf_t tt = {0};
            type_text(bt, &tt);
            snprintf(msg, sizeof msg, "can't make a slice of %s (type %s): only of an "
                     "array, a pointer or a slice", xs, tt.data);
            strbuf_free(&tt);
        }
        error_w(w, n->name, msg);
        strbuf_free(&open);
        return;
    }
    strbuf_t end = {0};
    if (!hi) strbuf_add_str(&end, "SIZE_MAX");
    strbuf_add_str(&end, check_args());
    strbuf_add_str(&end, ")");
    set_token(w, n->name, open.data);                        // [
    set_token(w, n->op, has_lo ? ", " : "0, ");              // ..
    set_token(w, n->last, end.data);                         // ]
    strbuf_free(&open);
    strbuf_free(&end);
    slice_helper_at(w, helper, elem, base->first);
}

// arg is an array or a string where slice type st is wanted: written as
// slice_of__int(a, sizeof(a) / sizeof(a)[0], 0, SIZE_MAX), or with brace
// (an initializer, also of a global) as { a, sizeof(a) / sizeof(a)[0] }.
// "abc" has length 3 (sizeof("abc") - 1).
static void slice_from(walker_t *w, const node_t *arg, ctype_t st, int brace) {
    if (!is_slice(st)) return;
    ctype_t at = expr_type(w, arg);
    if (is_slice(at) || at.arrays != 1) return;
    strbuf_t b = {0}, tail = {0};
    range_c_text(w, arg->first, arg->last, &b);
    strbuf_add_str(&tail, ", sizeof(");
    strbuf_add_str(&tail, b.data);
    if (arg->kind == NODE_STRING) {
        strbuf_add_str(&tail, ") - 1");
    } else {
        strbuf_add_str(&tail, ") / sizeof(");
        strbuf_add_str(&tail, b.data);
        strbuf_add_str(&tail, ")[0]");
    }
    strbuf_free(&b);
    if (brace) {
        strbuf_add_str(&tail, " }");
        wrap_token(w, arg->last, "", tail.data);
        wrap_token(w, arg->first, "{ ", "");
    } else {
        strbuf_add_str(&tail, ", 0, SIZE_MAX");
        strbuf_add_str(&tail, check_args());
        strbuf_add_str(&tail, ")");
        wrap_token(w, arg->last, "", tail.data);          // (before the name: in a
        slice_helper_at(w, "slice_of", st.args[0], arg->first);   // generic it
    }                                                       // takes the token's text)
    strbuf_free(&tail);
}

// int a[..] = {1, 5, 9}: a hidden array and its slice,
// { (int[]){1, 5, 9}, 3 } (for globals too: the array is static there).
// Items for a slice of slices or of strings become slices the same way.
static void slice_from_list(walker_t *w, const node_t *list, ctype_t st) {
    ctype_t elem = st.args[0];
    if (is_slice(elem)) {                           // {{1, 2}, {3}}, {"ab", "c"}
        for (size_t k = 0; k < list->kid_count; k++) {
            const node_t *item = list->kids[k];
            if (item->kind == NODE_INIT_LIST) slice_from_list(w, item, elem);
            else slice_from(w, item, elem, 1);
        }
    }
    if (list->kid_count == 0) {                     // {}: no items
        set_token(w, list->first, "{ 0, 0 ");
        return;
    }
    strbuf_t type = {0}, open = {0}, close = {0};
    strbuf_add_str(&type, "(");
    if (elem.is_const) strbuf_add_str(&type, "const ");
    type_c_spelling(elem, &type);
    strbuf_add_str(&type, "[])");
    // how many: counted, unless [3] = x or # lines can change it
    int counted = 1;
    for (size_t k = 0; k < list->kid_count; k++) {
        if (list->kids[k]->kind == NODE_DESIGNATED) counted = 0;
    }
    for (size_t i = list->first; i <= list->last; i++) {
        if (w->toks[i].kind == TOK_DIRECTIVE) counted = 0;
    }
    strbuf_add_str(&open, "{ ");
    strbuf_add_str(&open, type.data);
    char count[32];
    if (counted) {
        snprintf(count, sizeof count, "%zu", list->kid_count);
        strbuf_add_str(&close, ", ");
        strbuf_add_str(&close, count);
        strbuf_add_str(&close, " }");
    } else {
        strbuf_t items = {0};
        range_c_text(w, list->first, list->last, &items);
        strbuf_add_str(&close, ", sizeof(");
        strbuf_add_str(&close, type.data);
        strbuf_add_str(&close, items.data);
        strbuf_add_str(&close, ") / sizeof(");
        strbuf_add_str(&close, type.data);
        strbuf_add_str(&close, items.data);
        strbuf_add_str(&close, ")[0] }");
        strbuf_free(&items);
    }
    wrap_token(w, list->last, "", close.data);
    wrap_token(w, list->first, open.data, "");
    strbuf_free(&type);
    strbuf_free(&open);
    strbuf_free(&close);
}

// The type of parameter j of the function named by token `name` of g
// (int[..] s; also without a name: int[..]).
static ctype_t param_at(const cl_file_t *g, size_t name, size_t j) {
    const token_t *toks = g->tokens.items;
    size_t open = name + 1;
    if (!is_punct(&toks[open], "(")) return UNKNOWN_TYPE;
    size_t close = match(toks, open), part = open + 1, k = 0;
    for (size_t i = open + 1; i <= close; i++) {
        if (i < close && is_open(&toks[i])) {
            i = match(toks, i);
            continue;
        }
        if (i != close && !is_punct(&toks[i], ",")) continue;
        if (k++ == j) {
            size_t pn = declarator_name(toks, part, i);
            ctype_t t = pn != NO_TOKEN ? declared_type(g, part, part, pn)
                                       : written_type(g, part, i);
            t.arrays = 0;
            return t;
        }
        part = i + 1;
    }
    return UNKNOWN_TYPE;
}

// f(a) with a slice parameter: an array or string argument becomes one.
static void slice_args(walker_t *w, const node_t *n) {
    const node_t *callee = n->kids[0];
    const node_t *def;
    const cl_file_t *owner;
    ctype_t types[MAX_TYPE_PARAMS];
    if (generic_call(w, n, &owner, &def, types, 0)) {          // sum(a)
        const node_t *func = def->kids[0];
        for (size_t j = 1; j < n->kid_count; j++) {
            ctype_t p = param_at(owner, func->name, j - 1);
            slice_from(w, n->kids[j], substitute_type(owner, def, types, p), 0);
        }
        return;
    }
    if (callee->kind != NODE_NAME || find_var(w, &w->toks[callee->first])) return;
    const cl_file_t *m;
    const node_t *item;
    size_t name;
    if (!module_item(w->f, callee->first, &m, &item, &name) &&
        !plain_item(w->f, callee->first, &m, &item, &name)) {
        return;
    }
    if (item->kind != NODE_FUNC && item->kind != NODE_DECL) return;
    for (size_t j = 1; j < n->kid_count; j++) {
        slice_from(w, n->kids[j], param_at(m, name, j - 1), 0);
    }
}

// int[..] s = a, t = "abc";  the values (also of globals): { a, ... }
static void slice_decl_values(walker_t *w, const node_t *n) {
    for (size_t k = 0; k < n->kid_count; k++) {
        const node_t *v = n->kids[k];
        if (v->first == 0 || !is_punct(&w->toks[v->first - 1], "=")) continue;
        size_t name = NO_TOKEN;
        for (size_t i = 0; i < n->name_count; i++) {
            if (n->names[i] < v->first && (name == NO_TOKEN || n->names[i] > name)) {
                name = n->names[i];
            }
        }
        if (name == NO_TOKEN) continue;
        ctype_t t = declared_type(w->f, n->first, part_start(w->toks, n, name), name);
        if (v->kind == NODE_INIT_LIST && is_slice(t)) slice_from_list(w, v, t);
        else slice_from(w, v, t, 1);
    }
}

static void visit_node(walker_t *w, const node_t *n);

// Expressions whose type -types prints (not type names or { } lists).
static int is_value(const node_t *n) {
    return n->kind >= NODE_NAME && n->kind != NODE_TYPE &&
           n->kind != NODE_INIT_LIST && n->kind != NODE_DESIGNATED &&
           n->kind != NODE_GENERIC_CASE;
}

// clc -types: one line per expression: where, the expression, its type.
static void print_type(walker_t *w, const node_t *n) {
    char text[64];
    expr_text(w, n, text, sizeof text);
    strbuf_t type = {0};
    type_text(expr_type(w, n), &type);
    const token_t *t = &w->toks[n->first];
    printf("%4u:%-3u %*s%-*s %s\n", t->line, t->col, w->indent * 2, "",
           36 - w->indent * 2 > 8 ? 36 - w->indent * 2 : 8, text, type.data);
    strbuf_free(&type);
}

static void visit(walker_t *w, const node_t *n) {
    int value = w->print && is_value(n);
    if (value) {
        print_type(w, n);
        w->indent++;
    }
    visit_node(w, n);
    if (value) w->indent--;
}

static void visit_node(walker_t *w, const node_t *n) {
    size_t mark = w->count;

    switch (n->kind) {
    case NODE_FUNC:
        for (size_t i = 0; i < n->name_count; i++) {
            add_var(w, n->names[i], param_type(w->f, n, n->names[i]));
        }
        visit(w, n->kids[0]);
        break;
    case NODE_DECL:
        // in C a name is known right after its declarator, so add first
        for (size_t i = 0; i < n->name_count; i++) {
            size_t name = n->names[i];
            if (is_punct(&w->toks[name + 1], "(")) continue;   // a function
            add_var(w, name, declared_type(w->f, n->first,
                                           part_start(w->toks, n, name), name));
        }
        for (size_t i = 0; i < n->kid_count; i++) visit(w, n->kids[i]);
        if (!w->print) slice_decl_values(w, n);
        return;                  // the names stay for the rest of the block
    case NODE_CALL: {
        // inner parts first: in b.with(1).count() the outer rewrite goes
        // around what the inner one wrote
        ctype_t xt;
        const node_t *gdef;
        const node_t *callee = n->kids[0];
        const cl_file_t *fo;
        if (method_of(w, callee, &xt, &gdef, &fo)) {
            // x.name(...) is a method call: its "." is not a field access
            // (the receiver rewrite handles pointers), so skip the member
            visit(w, callee->kids[0]);
            for (size_t i = 1; i < n->kid_count; i++) visit(w, n->kids[i]);
            if (!w->print) receiver_call(w, n);
        } else {
            for (size_t i = 0; i < n->kid_count; i++) visit(w, n->kids[i]);
            if (!w->print) slice_args(w, n);
            if (!w->print) generic_call_rewrite(w, n);
            if (!w->print) fill_defaults(w, n);
        }
        return;
    }
    case NODE_FILE:
        for (size_t i = 0; i < n->kid_count; i++) {
            w->item = i;                         // for generic versions
            w->in_generic = n->kids[i]->kind == NODE_GENERIC_DEF;
            visit(w, n->kids[i]);
        }
        return;
    case NODE_MEMBER:
        visit(w, n->kids[0]);
        if (!w->print) dot_on_pointer(w, n);
        return;
    case NODE_BINARY:
    case NODE_UNARY:
        for (size_t i = 0; i < n->kid_count; i++) visit(w, n->kids[i]);
        if (!w->print && w->toks[n->op].kind == TOK_OPNAME) operator_call(w, n);
        if (!w->print && n->kind == NODE_BINARY && is_punct(&w->toks[n->op], "=")) {
            slice_from(w, n->kids[1], expr_type(w, n->kids[0]), 0);   // s = a;
        }
        return;
    case NODE_RETURN: {
        for (size_t i = 0; i < n->kid_count; i++) visit(w, n->kids[i]);
        // return a;  in a function that returns a slice
        const node_t *func = w->f->tree->kids[w->item];
        if (func->kind == NODE_GENERIC_DEF) func = func->kids[0];
        if (!w->print && n->kid_count == 1 && func->kind == NODE_FUNC) {
            slice_from(w, n->kids[0], item_type(w->f, func, func->name, 1), 0);
        }
        return;
    }
    case NODE_INDEX:
        for (size_t i = 0; i < n->kid_count; i++) visit(w, n->kids[i]);
        if (!w->print) slice_index_rewrite(w, n);
        return;
    case NODE_SLICE:
        for (size_t i = 0; i < n->kid_count; i++) visit(w, n->kids[i]);
        if (!w->print) slice_rewrite(w, n);
        return;
    default:
        for (size_t i = 0; i < n->kid_count; i++) visit(w, n->kids[i]);
        break;
    }

    if (n->kind != NODE_FILE) w->count = mark;   // locals end with the block
}

void print_types(cl_file_t *f) {
    walker_t w = {f, f->tokens.items, NULL, 0, 0, 0, 1, 0, 0, 0, NULL, NULL,
                  {NULL}, 0};
    visit(&w, f->tree);
    free(w.vars);
}

int type_rewrites(cl_file_t *f) {
    walker_t w = {f, f->tokens.items, NULL, 0, 0, 0, 0, 0, 0, 0, NULL, NULL,
                  {NULL}, 0};
    visit(&w, f->tree);
    free(w.vars);
    return !w.failed;
}
