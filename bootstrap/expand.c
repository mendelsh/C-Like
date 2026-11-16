#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>

#line 1 "src/expand.c-l"
// Macro expansion: see expand.h.

#include "expand.h"
#line 5 "src/expand.c-l"
#include <stdio.h>
#line 6 "src/expand.c-l"
#include <stdlib.h>
#line 7 "src/expand.c-l"
#include <string.h>
#line 9 "src/expand.c-l"
#include "lexer.h"
#line 10 "src/expand.c-l"
#include "module.h"
#line 11 "src/expand.c-l"
#include "parser.h"
#line 12 "src/expand.c-l"
#include "util.h"
typedef struct macro_t macro_t;
typedef struct hide_t hide_t;
typedef struct macro_t macro_t;

#line 40 "src/expand.c-l"
// The macros a token must not be expanded as: the ones whose expansion
// made it (in C a macro is not expanded inside itself).
typedef struct hide_t {
    const struct macro_t *m;
    const struct hide_t *next;
} hide_t;
#line 47 "src/expand.c-l"
typedef struct {
    token_kind_t kind;
    const char *start;       // its text
    size_t len;
    unsigned line, col;      // src: its place in the file; else: the
                             // place of the macro's use
    unsigned char space;     // white space before it
    unsigned char src;       // written in the file (not in a macro's body)
    unsigned char noexp;     // a macro's name that stays as it is
    unsigned char paren;     // ... written (name), so C leaves it too
    unsigned char mark;      // stands for an empty argument next to ##
    int param;               // in a body: the parameter it names, or -1
    size_t index;            // read from the file just now: its index
                             // there (else NO_TOKEN)
    const hide_t *hide;
    const char *macro;       // the macro whose body it is from, or NULL
} xtok_t;
#line 65 "src/expand.c-l"
typedef struct {
    xtok_t *items;
    size_t count, cap;
} xlist_t;
#line 119 "src/expand.c-l"
// ------------------------------------------------------------------
// The macros of a group of files
// ------------------------------------------------------------------

typedef struct macro_t {
    const char *name;        // (ends with '\0')
    int func;                // NAME(a, b): used with ( )
    size_t param_count;
    int variadic;            // its last parameter takes the rest (...)
    xlist_t body;
    int ops;                 // its body has # or ##
    int ok;                  // clc can expand it
} macro_t;
#line 133 "src/expand.c-l"
// A name with #define lines.
typedef struct {
    const char *name;
    size_t len;
    macro_t *defs;           // all its #define lines
    size_t def_count, def_cap;
    int c_only;              // defined in an #if, in a function, in a
                             // header; or it has an #undef
    int usable;              // clc expands its uses
    int raw_args;            // a C macro with # or ## in its body: its
                             // arguments are left as written
    int visiting;
} entry_t;
#line 147 "src/expand.c-l"
typedef struct {
    entry_t *items;
    size_t count, cap;
    size_t *slots;           // name -> index + 1 (0: free)
    size_t slot_count;
    size_t usable;           // how many are
} table_t;
#line 464 "src/expand.c-l"
// ------------------------------------------------------------------
// The new text of a file
// ------------------------------------------------------------------

typedef struct {
    const cl_file_t *f;
    strbuf_t code;           // the text being made
    token_list_t toks;       // its tokens (start: set at the end)
    size_t *offs;            // where each starts in code
    size_t off_cap;
    const char *copied;      // the old text is done up to here ...
    unsigned src_line;       // ... which is on this line
    unsigned line;           // the line the new text is on
    int in_use;              // a macro's use is being replaced
    int have_last;           // the last token written:
    token_kind_t last_kind;
    char last_char;
    const char *last_end;    // (the end of its text where it came from)
    int changed;
} out_t;
#line 599 "src/expand.c-l"
// ------------------------------------------------------------------
// Expanding
// ------------------------------------------------------------------

typedef struct {
    const table_t *tab;
    xlist_t pend;            // tokens to read before the file's: the next
                             // one is the last
    const cl_file_t *f;      // or NULL: only pend (an argument)
    size_t next;             // the file's next token
    out_t *out;              // (with f)
    int raw;                 // inside the ( ) of a C macro with # or ##:
                             // how deep
    int raw_next;            // its ( comes next
} stream_t;
#line 667 "src/expand.c-l"
typedef struct {
    const xtok_t *t;
    size_t n;
} arg_t;
#line 19 "src/expand.c-l"
static void *keep(size_t n);
#line 28 "src/expand.c-l"
static char *keep_text(const char *s, size_t n);
#line 70 "src/expand.c-l"
static void xpush(xlist_t *l, xtok_t t);
#line 82 "src/expand.c-l"
static int is_p(const xtok_t *t, const char *text);
#line 87 "src/expand.c-l"
static int hidden(const hide_t *h, const struct macro_t *m);
#line 94 "src/expand.c-l"
static const hide_t *hide_add(const hide_t *h, const struct macro_t *m);
#line 102 "src/expand.c-l"
static const hide_t *hide_both(const hide_t *a, const hide_t *b);
#line 111 "src/expand.c-l"
static const hide_t *hide_either(const hide_t *a, const hide_t *b);
#line 155 "src/expand.c-l"
static size_t name_hash(const char *s, size_t n);
#line 161 "src/expand.c-l"
static void index_entry(table_t *t, size_t i);
#line 167 "src/expand.c-l"
static entry_t *find(const table_t *t, const char *s, size_t n);
#line 177 "src/expand.c-l"
static entry_t *find_or_add(table_t *t, const char *s, size_t n);
#line 206 "src/expand.c-l"
static int word_start(char c);
#line 210 "src/expand.c-l"
static int word_char(char c);
#line 214 "src/expand.c-l"
static int blank(char c);
#line 220 "src/expand.c-l"
static char *one_line(const token_t *t, size_t *len);
#line 240 "src/expand.c-l"
static int line_word(const char *s, size_t len, const char *word, const char **rest);
#line 258 "src/expand.c-l"
static void read_define(const char *text, size_t len, macro_t *m);
#line 359 "src/expand.c-l"
static void add_define(table_t *t, const char *name, size_t len, int c_only);
#line 376 "src/expand.c-l"
static int tis(const token_t *t, token_kind_t kind, const char *text);
#line 382 "src/expand.c-l"
static void scan_file(table_t *t, const cl_file_t *f, int header);
#line 421 "src/expand.c-l"
static int reaches(const table_t *t, entry_t *e, const entry_t *target);
#line 439 "src/expand.c-l"
static int system_name(const entry_t *e);
#line 445 "src/expand.c-l"
static void decide(table_t *t);
#line 485 "src/expand.c-l"
static void put(out_t *o, const char *s, size_t n);
#line 492 "src/expand.c-l"
static void put_token(out_t *o, token_kind_t kind, const char *s, size_t n,
                      unsigned line, unsigned col, const char *macro);
#line 518 "src/expand.c-l"
static int glues(const out_t *o, token_kind_t kind, const char *b);
#line 534 "src/expand.c-l"
static int at_space(const out_t *o);
#line 541 "src/expand.c-l"
static void leave_use(out_t *o);
#line 549 "src/expand.c-l"
static void put_file_token(out_t *o, size_t i);
#line 565 "src/expand.c-l"
static void use_file_token(out_t *o, size_t i, int first);
#line 581 "src/expand.c-l"
static void put_made(out_t *o, const xtok_t *t);
#line 615 "src/expand.c-l"
static xtok_t file_tok(const cl_file_t *f, size_t i);
#line 631 "src/expand.c-l"
static int peek_tok(const stream_t *s, xtok_t *t);
#line 641 "src/expand.c-l"
static int read_tok(stream_t *s, xtok_t *t);
#line 651 "src/expand.c-l"
static void push_back(stream_t *s, const xlist_t *l);
#line 655 "src/expand.c-l"
static int next_out(stream_t *s, xtok_t *t);
#line 658 "src/expand.c-l"
static void expand_list(const table_t *tab, const xtok_t *toks, size_t n, xlist_t *out);
#line 673 "src/expand.c-l"
static xtok_t stringize(const arg_t *a);
#line 700 "src/expand.c-l"
static int paste(xtok_t *left, const xtok_t *right);
#line 727 "src/expand.c-l"
static int substitute(const table_t *tab, const macro_t *m, const xtok_t *name,
                      const arg_t *args, const hide_t *hs, xlist_t *out);
#line 848 "src/expand.c-l"
static int read_call(stream_t *s, xlist_t *all);
#line 866 "src/expand.c-l"
static size_t split_args(const xlist_t *all, int braces, size_t *from, size_t *to);
#line 887 "src/expand.c-l"
static int match_args(const macro_t *m, const xlist_t *all, arg_t *args);
#line 914 "src/expand.c-l"
static int next_out(stream_t *s, xtok_t *t);
#line 980 "src/expand.c-l"
static int uses_any(const table_t *tab, const cl_file_t *f);
#line 990 "src/expand.c-l"
static void expand_file(const table_t *tab, cl_file_t *f);
#line 1024 "src/expand.c-l"
int expand_macros(cl_file_t **files, size_t n);
#line 34 "src/expand.c-l"
// ------------------------------------------------------------------
// Tokens while expanding
// ------------------------------------------------------------------

struct macro_t;
#line 14 "src/expand.c-l"
// ------------------------------------------------------------------
// Memory. Macro bodies and the texts # and ## make live until clc ends
// (tokens point at them while a file is expanded).
// ------------------------------------------------------------------

static void *keep(size_t n) {
    void *p = calloc(1, n ? n : 1);
    if (!p) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    return p;
}
#line 28 "src/expand.c-l"
static char *keep_text(const char *s, size_t n) {
    char *c = keep(n + 1);
    memcpy(c, s, n);
    return c;
}
#line 70 "src/expand.c-l"
static void xpush(xlist_t *l, xtok_t t) {
    if (l->count == l->cap) {
        l->cap = l->cap ? l->cap * 2 : 16;
        l->items = realloc(l->items, l->cap * sizeof *l->items);
        if (!l->items) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
    }
    l->items[l->count++] = t;
}
#line 82 "src/expand.c-l"
static int is_p(const xtok_t *t, const char *text) {
    return t->kind == TOK_PUNCT && t->len == strlen(text) &&
           memcmp(t->start, text, t->len) == 0;
}
#line 87 "src/expand.c-l"
static int hidden(const hide_t *h, const struct macro_t *m) {
    for (; h; h = h->next) {
        if (h->m == m) return 1;
    }
    return 0;
}
#line 94 "src/expand.c-l"
static const hide_t *hide_add(const hide_t *h, const struct macro_t *m) {
    hide_t *n = keep(sizeof *n);
    n->m = m;
    n->next = h;
    return n;
}
#line 101 "src/expand.c-l"
// The macros in a and in b.
static const hide_t *hide_both(const hide_t *a, const hide_t *b) {
    const hide_t *r = NULL;
    for (; a; a = a->next) {
        if (hidden(b, a->m)) r = hide_add(r, a->m);
    }
    return r;
}
#line 110 "src/expand.c-l"
// The macros in a or in b.
static const hide_t *hide_either(const hide_t *a, const hide_t *b) {
    const hide_t *r = b;
    for (; a; a = a->next) {
        if (!hidden(b, a->m)) r = hide_add(r, a->m);
    }
    return r;
}
#line 155 "src/expand.c-l"
static size_t name_hash(const char *s, size_t n) {
    size_t h = 1469598103u;
    for (size_t i = 0; i < n; i++) h = (h ^ (unsigned char)s[i]) * 16777619u;
    return h;
}
#line 161 "src/expand.c-l"
static void index_entry(table_t *t, size_t i) {
    size_t at = name_hash(t->items[i].name, t->items[i].len) & (t->slot_count - 1);
    while (t->slots[at]) at = (at + 1) & (t->slot_count - 1);
    t->slots[at] = i + 1;
}
#line 167 "src/expand.c-l"
static entry_t *find(const table_t *t, const char *s, size_t n) {
    if (!t->slot_count) return NULL;
    size_t at = name_hash(s, n) & (t->slot_count - 1);
    for (; t->slots[at]; at = (at + 1) & (t->slot_count - 1)) {
        entry_t *e = &t->items[t->slots[at] - 1];
        if (e->len == n && memcmp(e->name, s, n) == 0) return e;
    }
    return NULL;
}
#line 177 "src/expand.c-l"
static entry_t *find_or_add(table_t *t, const char *s, size_t n) {
    entry_t *e = find(t, s, n);
    if (e) return e;
    if (t->count == t->cap) {
        t->cap = t->cap ? t->cap * 2 : 32;
        t->items = realloc(t->items, t->cap * sizeof *t->items);
        if (!t->items) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
    }
    if ((t->count + 1) * 2 > t->slot_count) {            // grow the index
        free(t->slots);
        t->slot_count = t->slot_count ? t->slot_count * 2 : 64;
        t->slots = calloc(t->slot_count, sizeof *t->slots);
        if (!t->slots) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        for (size_t i = 0; i < t->count; i++) index_entry(t, i);
    }
    e = &t->items[t->count];
    memset(e, 0, sizeof *e);
    e->name = keep_text(s, n);
    e->len = n;
    index_entry(t, t->count++);
    return e;
}
#line 206 "src/expand.c-l"
static int word_start(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}
#line 210 "src/expand.c-l"
static int word_char(char c) {
    return word_start(c) || (c >= '0' && c <= '9');
}
#line 214 "src/expand.c-l"
static int blank(char c) {
    return c == ' ' || c == '\t';
}
#line 218 "src/expand.c-l"
// A # line's text as one line: "\" + line ending taken out (C joins the
// lines first), other line endings (in a /* */ comment) are spaces.
static char *one_line(const token_t *t, size_t *len) {
    char *out = keep(t->len + 1);
    size_t n = 0;
    for (size_t i = 0; i < t->len; i++) {
        char c = t->start[i];
        if (c == '\\' && i + 1 < t->len && t->start[i + 1] == '\n') {
            i++;
        } else if (c == '\\' && i + 2 < t->len && t->start[i + 1] == '\r' &&
                   t->start[i + 2] == '\n') {
            i += 2;
        } else {
            out[n++] = c == '\n' || c == '\r' ? ' ' : c;
        }
    }
    *len = n;
    return out;
}
#line 238 "src/expand.c-l"
// Is the line "#word ..." ("# word" too)? Then *rest: after the word and
// the spaces after it.
static int line_word(const char *s, size_t len, const char *word, const char **rest) {
    size_t i = 0;
    while (i < len && blank(s[i])) i++;
    if (i == len || s[i] != '#') return 0;
    i++;
    while (i < len && blank(s[i])) i++;
    size_t n = strlen(word);
    if (len - i < n || memcmp(s + i, word, n) != 0) return 0;
    i += n;
    if (i < len && word_char(s[i])) return 0;            // #ifdef is not #if
    while (i < len && blank(s[i])) i++;
    *rest = s + i;
    return 1;
}
#line 255 "src/expand.c-l"
// Reads a #define: `text` (kept) starts at its name. m->ok says if clc
// can expand it; m->func and m->ops are right either way when the line
// can be read at all.
static void read_define(const char *text, size_t len, macro_t *m) {
    memset(m, 0, sizeof *m);
    size_t n = 0;
    while (n < len && word_char(text[n])) n++;
    m->name = keep_text(text, n);
    m->func = n < len && text[n] == '(';

    token_list_t l = {0};
    if (!lex_line(text + n, len - n, &l)) {
        // (a body clc's lexer can't read: does it have a # or ##?)
        m->ops = memchr(text + n, '#', len - n) != NULL;
        token_list_free(&l);
        return;
    }
    const token_t *toks = l.items;
    size_t i = 0;
    const token_t *params[64];
    int ok = 1;
    if (m->func) {
        i = 1;                                           // after the (
        for (;;) {
            const token_t *t = &toks[i];
            if (m->param_count == 64) ok = 0;
            if (!ok) break;
            if (t->kind == TOK_PUNCT && tok_is(t, ")") && m->param_count == 0) {
                i++;
                break;
            }
            if (t->kind == TOK_PUNCT && tok_is(t, "...")) {      // (a, ...)
                static const token_t va = {TOK_NAME, "__VA_ARGS__", 11, 0, 0, NULL};
                params[m->param_count++] = &va;
                m->variadic = 1;
                i++;
            } else if (t->kind == TOK_NAME) {
                for (size_t k = 0; k < m->param_count; k++) {
                    if (params[k]->len == t->len &&
                        memcmp(params[k]->start, t->start, t->len) == 0) {
                        ok = 0;                          // the same name twice
                    }
                }
                params[m->param_count++] = t;
                i++;
                if (toks[i].kind == TOK_PUNCT && tok_is(&toks[i], "...")) {
                    m->variadic = 1;                     // (a, rest...): GNU
                    i++;
                }
            } else {
                ok = 0;
                break;
            }
            if (toks[i].kind == TOK_PUNCT && tok_is(&toks[i], ")")) {
                i++;
                break;
            }
            if (m->variadic || toks[i].kind != TOK_PUNCT || !tok_is(&toks[i], ",")) {
                ok = 0;
                break;
            }
            i++;
        }
    }
    for (; ok && toks[i].kind != TOK_EOF; i++) {
        const token_t *t = &toks[i];
        xtok_t x = {0};
        x.kind = t->kind;
        x.start = t->start;
        x.len = t->len;
        x.space = m->body.count > 0 && t->start > toks[i - 1].start + toks[i - 1].len;
        x.param = -1;
        x.index = NO_TOKEN;
        if (t->kind == TOK_NAME) {
            for (size_t k = 0; k < m->param_count; k++) {
                if (params[k]->len == t->len &&
                    memcmp(params[k]->start, t->start, t->len) == 0) {
                    x.param = (int)k;
                }
            }
            // (clc doesn't do __VA_OPT__; __VA_ARGS__ needs a ...)
            if (tok_is(t, "__VA_OPT__") || (x.param < 0 && tok_is(t, "__VA_ARGS__"))) {
                ok = 0;
            }
        }
        if (t->kind == TOK_PUNCT && (tok_is(t, "##") || (m->func && tok_is(t, "#")))) {
            m->ops = 1;
        }
        xpush(&m->body, x);
    }
    // a # needs a parameter after it, a ## something on both sides
    for (size_t k = 0; ok && k < m->body.count; k++) {
        const xtok_t *x = &m->body.items[k];
        if (m->func && is_p(x, "#") &&
            (k + 1 == m->body.count || m->body.items[k + 1].param < 0)) {
            ok = 0;
        }
        if (is_p(x, "##") && (k == 0 || k + 1 == m->body.count)) ok = 0;
    }
    if (!ok && !m->ops) m->ops = memchr(text + n, '#', len - n) != NULL;
    m->ok = ok;
    token_list_free(&l);
}
#line 359 "src/expand.c-l"
static void add_define(table_t *t, const char *name, size_t len, int c_only) {
    size_t n = 0;
    while (n < len && word_char(name[n])) n++;
    if (n == 0 || !word_start(name[0])) return;
    entry_t *e = find_or_add(t, name, n);
    if (e->def_count == e->def_cap) {
        e->def_cap = e->def_cap ? e->def_cap * 2 : 1;
        e->defs = realloc(e->defs, e->def_cap * sizeof *e->defs);
        if (!e->defs) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
    }
    read_define(name, len, &e->defs[e->def_count++]);
    if (c_only) e->c_only = 1;
}
#line 376 "src/expand.c-l"
static int tis(const token_t *t, token_kind_t kind, const char *text) {
    return t->kind == kind && tok_is(t, text);
}
#line 380 "src/expand.c-l"
// The #define and #undef lines of file f. header: a C header (all of its
// macros are the C compiler's).
static void scan_file(table_t *t, const cl_file_t *f, int header) {
    const token_t *toks = f->tokens.items;
    int cond = 0;        // inside how many #if ... #endif
    int depth = 0;       // inside how many { } (of a function, a struct)
    for (size_t i = 0; i < f->tokens.count; i++) {
        const token_t *tok = &toks[i];
        if (tok->kind == TOK_PUNCT && tok_is(tok, "{")) {
            // static { ... } and extern "C" { ... } are still the top level
            int outer = depth == 0 && i > 0 &&
                        (tis(&toks[i - 1], TOK_NAME, "static") ||
                         (toks[i - 1].kind == TOK_STRING && i > 1 &&
                          tis(&toks[i - 2], TOK_NAME, "extern")));
            if (!outer) depth++;
        } else if (tok->kind == TOK_PUNCT && tok_is(tok, "}")) {
            if (depth > 0) depth--;
        }
        if (tok->kind != TOK_DIRECTIVE) continue;
        size_t len;
        char *line = one_line(tok, &len);
        const char *rest;
        if (line_word(line, len, "if", &rest) || line_word(line, len, "ifdef", &rest) ||
            line_word(line, len, "ifndef", &rest)) {
            cond++;
        } else if (line_word(line, len, "endif", &rest)) {
            if (cond > 0) cond--;
        } else if (line_word(line, len, "define", &rest)) {
            add_define(t, rest, len - (size_t)(rest - line),
                       header || cond > 0 || depth > 0);
            continue;                                    // (its text is kept)
        } else if (line_word(line, len, "undef", &rest)) {
            size_t n = 0;
            while (rest + n < line + len && word_char(rest[n])) n++;
            if (n) find_or_add(t, rest, n)->c_only = 1;
        }
        free(line);
    }
}
#line 420 "src/expand.c-l"
// Can entry e's macros reach `target` through the names in their bodies?
static int reaches(const table_t *t, entry_t *e, const entry_t *target) {
    if (e->visiting) return 0;
    e->visiting = 1;
    int found = 0;
    for (size_t d = 0; !found && d < e->def_count; d++) {
        const xlist_t *b = &e->defs[d].body;
        for (size_t k = 0; !found && k < b->count; k++) {
            const xtok_t *x = &b->items[k];
            if (x->kind != TOK_NAME || x->param >= 0) continue;
            entry_t *o = find(t, x->start, x->len);
            if (o) found = o == target || reaches(t, o, target);
        }
    }
    e->visiting = 0;
    return found;
}
#line 438 "src/expand.c-l"
// Names C keeps for the system: _GNU_SOURCE, __STDC_WANT_..., defined.
static int system_name(const entry_t *e) {
    if (e->len == 7 && memcmp(e->name, "defined", 7) == 0) return 1;
    return e->len > 1 && e->name[0] == '_' &&
           (e->name[1] == '_' || (e->name[1] >= 'A' && e->name[1] <= 'Z'));
}
#line 445 "src/expand.c-l"
static void decide(table_t *t) {
    for (size_t i = 0; i < t->count; i++) {
        entry_t *e = &t->items[i];
        e->usable = !e->c_only && e->def_count == 1 && e->defs[0].ok &&
                    !system_name(e);
    }
    for (size_t i = 0; i < t->count; i++) {              // names itself?
        entry_t *e = &t->items[i];
        if (e->usable && reaches(t, e, e)) e->usable = 0;
    }
    for (size_t i = 0; i < t->count; i++) {
        entry_t *e = &t->items[i];
        if (e->usable) t->usable++;
        for (size_t d = 0; !e->usable && d < e->def_count; d++) {
            if (e->defs[d].func && e->defs[d].ops) e->raw_args = 1;
        }
    }
}
#line 485 "src/expand.c-l"
static void put(out_t *o, const char *s, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (s[i] == '\n') o->line++;
    }
    strbuf_add(&o->code, s, n);
}
#line 492 "src/expand.c-l"
static void put_token(out_t *o, token_kind_t kind, const char *s, size_t n,
                      unsigned line, unsigned col, const char *macro) {
    if (o->toks.count == o->off_cap) {
        o->off_cap = o->off_cap ? o->off_cap * 2 : 256;
        o->offs = realloc(o->offs, o->off_cap * sizeof *o->offs);
        o->toks.items = realloc(o->toks.items, o->off_cap * sizeof *o->toks.items);
        if (!o->offs || !o->toks.items) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        o->toks.cap = o->off_cap;
    }
    token_t t = {kind, NULL, n, line, col, macro};
    o->offs[o->toks.count] = o->code.len;
    o->toks.items[o->toks.count++] = t;
    put(o, s, n);
    o->have_last = n > 0;
    if (n > 0) {
        o->last_kind = kind;
        o->last_char = s[n - 1];
        o->last_end = s + n;
    }
}
#line 516 "src/expand.c-l"
// Would writing b right after the last token make another token of the
// two (- and - a --, x and y a xy)? Then a space goes between them.
static int glues(const out_t *o, token_kind_t kind, const char *b) {
    if (!o->have_last) return 0;
    char x = o->last_char, y = b[0];
    token_kind_t a = o->last_kind;
    if (strchr("()[]{},;~?", x) || strchr("()[]{},;~?", y)) return 0;
    int aw = a == TOK_NAME || a == TOK_NUMBER || a == TOK_OPNAME;
    int bw = kind == TOK_NAME || kind == TOK_NUMBER || kind == TOK_OPNAME;
    if (aw && bw) return 1;
    if (a == TOK_NAME && (kind == TOK_STRING || kind == TOK_CHAR)) return 1;   // L"x"
    if (a == TOK_NUMBER && kind == TOK_PUNCT && (y == '.' || y == '+' || y == '-')) {
        return 1;                                        // 1.  1e+
    }
    if (a == TOK_PUNCT && kind == TOK_NUMBER && x == '.') return 1;            // .5
    return a == TOK_PUNCT && kind == TOK_PUNCT;
}
#line 534 "src/expand.c-l"
static int at_space(const out_t *o) {
    if (!o->code.len) return 1;
    char c = o->code.data[o->code.len - 1];
    return c == ' ' || c == '\t' || c == '\n';
}
#line 540 "src/expand.c-l"
// After a macro's use: back to the old text, on its line.
static void leave_use(out_t *o) {
    if (!o->in_use) return;
    while (o->line < o->src_line) put(o, "\n", 1);
    o->in_use = 0;
}
#line 547 "src/expand.c-l"
// File token i is written as it is, with the spaces and comments before
// it.
static void put_file_token(out_t *o, size_t i) {
    const token_t *t = &o->f->tokens.items[i];
    int was_use = o->in_use;
    leave_use(o);
    if (was_use && o->copied == t->start && !at_space(o) &&
        glues(o, t->kind, t->start)) {
        put(o, " ", 1);
    }
    put(o, o->copied, (size_t)(t->start - o->copied));
    put_token(o, t->kind, t->start, t->len, t->line, t->col, NULL);
    o->copied = t->start + t->len;
    o->src_line = o->line;
}
#line 563 "src/expand.c-l"
// File token i is used up by a macro's use: its text is not copied.
// first: it is the macro's name (the spaces before it are kept).
static void use_file_token(out_t *o, size_t i, int first) {
    const token_t *t = &o->f->tokens.items[i];
    if (first) {
        leave_use(o);
        put(o, o->copied, (size_t)(t->start - o->copied));
    }
    o->in_use = 1;
    o->changed = 1;
    o->copied = t->start + t->len;
    o->src_line = t->line;
    for (size_t k = 0; k < t->len; k++) {
        if (t->start[k] == '\n') o->src_line++;
    }
}
#line 580 "src/expand.c-l"
// A token a macro's use made.
static void put_made(out_t *o, const xtok_t *t) {
    if (t->src && t->line > o->line) {
        // an argument's token: on its own line, where it was
        while (o->line < t->line) put(o, "\n", 1);
        for (unsigned c = 1; c < t->col && c < 120; c++) put(o, " ", 1);
    } else if (!at_space(o) &&
               (t->space || (t->start != o->last_end && glues(o, t->kind, t->start)))) {
        put(o, " ", 1);
    }
    if (t->paren) {
        put_token(o, TOK_PUNCT, "(", 1, o->line, t->col, t->macro);
        put_token(o, t->kind, t->start, t->len, o->line, t->col, t->macro);
        put_token(o, TOK_PUNCT, ")", 1, o->line, t->col, t->macro);
        return;
    }
    put_token(o, t->kind, t->start, t->len, o->line, t->col, t->macro);
}
#line 615 "src/expand.c-l"
static xtok_t file_tok(const cl_file_t *f, size_t i) {
    const token_t *t = &f->tokens.items[i];
    xtok_t x = {0};
    x.kind = t->kind;
    x.start = t->start;
    x.len = t->len;
    x.line = t->line;
    x.col = t->col;
    x.space = i == 0 || t->start > f->tokens.items[i - 1].start + f->tokens.items[i - 1].len;
    x.src = 1;
    x.param = -1;
    x.index = i;
    return x;
}
#line 630 "src/expand.c-l"
// The next token, not taken. 0: none (the end, or a # line comes next).
static int peek_tok(const stream_t *s, xtok_t *t) {
    if (s->pend.count) {
        *t = s->pend.items[s->pend.count - 1];
        return 1;
    }
    if (!s->f || s->next >= s->f->tokens.count) return 0;
    *t = file_tok(s->f, s->next);
    return t->kind != TOK_EOF && t->kind != TOK_DIRECTIVE;
}
#line 641 "src/expand.c-l"
static int read_tok(stream_t *s, xtok_t *t) {
    if (s->pend.count) {
        *t = s->pend.items[--s->pend.count];
        return 1;
    }
    if (!s->f || s->next >= s->f->tokens.count) return 0;
    *t = file_tok(s->f, s->next++);
    return 1;
}
#line 651 "src/expand.c-l"
static void push_back(stream_t *s, const xlist_t *l) {
    for (size_t i = l->count; i > 0; i--) xpush(&s->pend, l->items[i - 1]);
}
#line 657 "src/expand.c-l"
// The tokens toks[0..n-1] with every macro in them expanded.
static void expand_list(const table_t *tab, const xtok_t *toks, size_t n, xlist_t *out) {
    stream_t sub = {0};
    sub.tab = tab;
    for (size_t i = n; i > 0; i--) xpush(&sub.pend, toks[i - 1]);
    xtok_t t;
    while (next_out(&sub, &t)) xpush(out, t);
    free(sub.pend.items);
}
#line 672 "src/expand.c-l"
// #x: the argument's text as a string.
static xtok_t stringize(const arg_t *a) {
    strbuf_t b = {0};
    strbuf_add(&b, "\"", 1);
    for (size_t k = 0; k < a->n; k++) {
        const xtok_t *t = &a->t[k];
        if (k && t->space) strbuf_add(&b, " ", 1);
        int quoted = t->kind == TOK_STRING || t->kind == TOK_CHAR;
        for (size_t i = 0; i < t->len; i++) {
            if (quoted && (t->start[i] == '"' || t->start[i] == '\\')) {
                strbuf_add(&b, "\\", 1);
            }
            strbuf_add(&b, t->start + i, 1);
        }
    }
    strbuf_add(&b, "\"", 1);
    xtok_t s = {0};
    s.kind = TOK_STRING;
    s.start = keep_text(b.data, b.len);
    s.len = b.len;
    s.param = -1;
    s.index = NO_TOKEN;
    strbuf_free(&b);
    return s;
}
#line 698 "src/expand.c-l"
// left ## right: left becomes the one token their texts make. Returns 0
// if they make none (or two).
static int paste(xtok_t *left, const xtok_t *right) {
    if (left->mark) {
        unsigned char space = left->space;
        *left = *right;
        left->space = space;
        return 1;
    }
    size_t len = left->len + right->len;
    char *text = keep(len + 1);
    memcpy(text, left->start, left->len);
    memcpy(text + left->len, right->start, right->len);
    token_list_t l = {0};
    int ok = lex_line(text, len, &l) && l.count == 2 && l.items[0].len == len;
    if (ok) {
        left->kind = l.items[0].kind;
        left->start = text;
        left->len = len;
        left->hide = hide_both(left->hide, right->hide);
        left->src = 0;
        left->noexp = left->paren = 0;
    }
    token_list_free(&l);
    return ok;
}
#line 725 "src/expand.c-l"
// The body of m with its arguments put in. name: the macro's name at the
// use. Returns 0 if a ## makes no token.
static int substitute(const table_t *tab, const macro_t *m, const xtok_t *name,
                      const arg_t *args, const hide_t *hs, xlist_t *out) {
    xlist_t *full = keep((m->param_count + 1) * sizeof *full);   // expanded
    char *have = keep(m->param_count + 1);
    const xtok_t *b = m->body.items;
    size_t n = m->body.count;
    int ok = 1;

    for (size_t i = 0; ok && i < n; i++) {
        xtok_t t = b[i];
        t.line = name->line;
        t.col = name->col;
        t.macro = m->name;

        if (m->func && is_p(&t, "#") && i + 1 < n && b[i + 1].param >= 0) {
            xtok_t s = stringize(&args[b[i + 1].param]);
            s.space = t.space;
            s.line = t.line;
            s.col = t.col;
            s.macro = t.macro;
            xpush(out, s);
            i++;
            continue;
        }

        if (is_p(&t, "##") && out->count > 0 && i + 1 < n) {
            xtok_t r = b[i + 1];
            r.line = name->line;
            r.col = name->col;
            r.macro = m->name;
            size_t at = out->count - 1;                  // the left side
            xtok_t *left = &out->items[at];
            int pasted = 1;
            if (r.param >= 0) {
                const arg_t *a = &args[r.param];
                int rest = m->variadic && (size_t)r.param == m->param_count - 1;
                if (rest && is_p(&b[i - 1], ",") && b[i - 1].param < 0) {
                    // , ## __VA_ARGS__ (GNU): no arguments, no comma
                    pasted = 0;
                    if (a->n == 0) out->count--;
                    for (size_t k = 0; k < a->n; k++) {
                        xtok_t x = a->t[k];
                        if (k == 0) x.space = r.space;
                        xpush(out, x);
                    }
                } else if (a->n > 0) {
                    ok = paste(left, &a->t[0]);
                    for (size_t k = 1; k < a->n; k++) xpush(out, a->t[k]);
                }
                i++;
            } else if (m->func && is_p(&r, "#") && i + 2 < n && b[i + 2].param >= 0) {
                xtok_t s = stringize(&args[b[i + 2].param]);
                s.line = r.line;
                s.col = r.col;
                s.macro = r.macro;
                ok = paste(left, &s);
                i += 2;
            } else {
                ok = paste(left, &r);
                i++;
            }
            left = &out->items[at];                      // (out may have moved)
            if (ok && pasted && !left->src) {
                left->line = name->line;
                left->col = name->col;
                left->macro = m->name;
            }
            continue;
        }

        if (t.param >= 0) {
            const arg_t *a = &args[t.param];
            if (i + 1 < n && is_p(&b[i + 1], "##")) {    // as written
                if (a->n == 0) {
                    xtok_t mark = {0};
                    mark.mark = 1;
                    mark.space = t.space;
                    mark.param = -1;
                    mark.index = NO_TOKEN;
                    xpush(out, mark);
                }
                for (size_t k = 0; k < a->n; k++) {
                    xtok_t x = a->t[k];
                    if (k == 0) x.space = t.space;
                    xpush(out, x);
                }
                continue;
            }
            if (!have[t.param]) {                        // its macros expanded
                expand_list(tab, a->t, a->n, &full[t.param]);
                have[t.param] = 1;
            }
            for (size_t k = 0; k < full[t.param].count; k++) {
                xtok_t x = full[t.param].items[k];
                if (k == 0) x.space = t.space;
                xpush(out, x);
            }
            continue;
        }
        xpush(out, t);
    }

    size_t count = 0;
    for (size_t k = 0; k < out->count; k++) {
        xtok_t x = out->items[k];
        if (x.mark) continue;
        x.hide = hide_either(x.hide, hs);
        x.param = -1;
        x.index = NO_TOKEN;
        out->items[count++] = x;
    }
    out->count = count;
    if (count) out->items[0].space = name->space;
    for (size_t k = 0; k < m->param_count; k++) free(full[k].items);
    free(full);
    free(have);
    return ok;
}
#line 846 "src/expand.c-l"
// Reads ( ... ) up to its ), into all. 0: it is not closed before the
// end or a # line.
static int read_call(stream_t *s, xlist_t *all) {
    int depth = 0;
    for (;;) {
        xtok_t t;
        if (!peek_tok(s, &t)) return 0;
        read_tok(s, &t);
        if (t.index != NO_TOKEN) {
            use_file_token(s->out, t.index, 0);
            t.index = NO_TOKEN;
        }
        xpush(all, t);
        if (is_p(&t, "(")) depth++;
        else if (is_p(&t, ")") && --depth == 0) return 1;
    }
}
#line 864 "src/expand.c-l"
// The arguments in all ("(" ... ")"): where each starts and ends (from,
// to: one more than the last). braces: a , inside { } doesn't split.
static size_t split_args(const xlist_t *all, int braces, size_t *from, size_t *to) {
    size_t count = 0, start = 1;
    int depth = 0, curly = 0;
    for (size_t i = 1; i + 1 < all->count; i++) {
        const xtok_t *t = &all->items[i];
        if (is_p(t, "(")) depth++;
        else if (is_p(t, ")")) depth--;
        else if (braces && is_p(t, "{")) curly++;
        else if (braces && is_p(t, "}") && curly > 0) curly--;
        else if (is_p(t, ",") && depth == 0 && curly == 0) {
            from[count] = start;
            to[count++] = i;
            start = i + 1;
        }
    }
    from[count] = start;
    to[count++] = all->count - 1;
    return count;
}
#line 886 "src/expand.c-l"
// The arguments of macro m's use, from all. 0: not as many as it takes.
static int match_args(const macro_t *m, const xlist_t *all, arg_t *args) {
    size_t *from = keep((all->count + 1) * sizeof *from);
    size_t *to = keep((all->count + 1) * sizeof *to);
    size_t named = m->param_count - (m->variadic ? 1 : 0);
    int ok = 0;
    for (int braces = 0; !ok && braces < 2; braces++) {
        size_t count = split_args(all, braces, from, to);
        int none = count == 1 && from[0] == to[0];       // F()
        if (m->variadic) ok = count >= named || (none && named == 0);
        else ok = count == m->param_count || (none && m->param_count == 0);
        if (!ok) continue;
        for (size_t k = 0; k < named; k++) {
            args[k].t = &all->items[from[k]];
            args[k].n = to[k] - from[k];
        }
        if (m->variadic) {                               // the rest, commas too
            args[named].t = count > named ? &all->items[from[named]] : NULL;
            args[named].n = count > named ? to[count - 1] - from[named] : 0;
        }
    }
    free(from);
    free(to);
    return ok;
}
#line 912 "src/expand.c-l"
// The next token that is not a macro's use (uses are replaced on the
// way). 0: no more.
static int next_out(stream_t *s, xtok_t *t) {
    for (;;) {
        if (!read_tok(s, t)) return 0;
        if (t->kind == TOK_DIRECTIVE || t->kind == TOK_EOF) {
            s->raw = s->raw_next = 0;
            return 1;
        }
        if (s->raw_next) {                               // the ( of a C macro
            s->raw_next = 0;
            s->raw = 1;
            return 1;
        }
        if (s->raw) {
            if (is_p(t, "(")) s->raw++;
            else if (is_p(t, ")")) s->raw--;
            return 1;
        }
        if (t->kind != TOK_NAME || t->noexp) return 1;
        const entry_t *e = find(s->tab, t->start, t->len);
        if (!e) return 1;
        xtok_t p;
        if (e->raw_args) {
            if (peek_tok(s, &p) && is_p(&p, "(")) s->raw_next = 1;
            return 1;
        }
        if (!e->usable) return 1;
        const macro_t *m = &e->defs[0];
        if (hidden(t->hide, m)) {                        // inside itself
            t->noexp = 1;
            t->paren = (unsigned char)m->func;
            return 1;
        }
        if (m->func && !(peek_tok(s, &p) && is_p(&p, "("))) return 1;

        xtok_t name = *t;
        if (name.index != NO_TOKEN) {
            use_file_token(s->out, name.index, 1);
            name.index = NO_TOKEN;
        }
        xlist_t all = {0}, made = {0};
        int ok;
        if (!m->func) {
            ok = substitute(s->tab, m, &name, NULL, hide_add(name.hide, m), &made);
        } else {
            arg_t *args = keep((m->param_count + 1) * sizeof *args);
            ok = read_call(s, &all) && match_args(m, &all, args);
            if (ok) {
                const hide_t *hs = hide_both(name.hide, all.items[all.count - 1].hide);
                ok = substitute(s->tab, m, &name, args, hide_add(hs, m), &made);
            }
            free(args);
        }
        if (ok) {
            push_back(s, &made);
        } else {
            // left as written, for the C compiler (it says what is wrong)
            push_back(s, &all);
            name.noexp = 1;
            xpush(&s->pend, name);
        }
        free(all.items);
        free(made.items);
    }
}
#line 979 "src/expand.c-l"
// Does f use a macro clc expands?
static int uses_any(const table_t *tab, const cl_file_t *f) {
    for (size_t i = 0; i < f->tokens.count; i++) {
        const token_t *t = &f->tokens.items[i];
        if (t->kind != TOK_NAME) continue;
        const entry_t *e = find(tab, t->start, t->len);
        if (e && e->usable) return 1;
    }
    return 0;
}
#line 990 "src/expand.c-l"
static void expand_file(const table_t *tab, cl_file_t *f) {
    out_t o = {0};
    o.f = f;
    o.copied = file_text(f);
    o.line = o.src_line = 1;
    stream_t s = {0};
    s.tab = tab;
    s.f = f;
    s.out = &o;

    xtok_t t;
    while (next_out(&s, &t)) {
        if (t.index != NO_TOKEN) put_file_token(&o, t.index);
        else put_made(&o, &t);
        if (t.kind == TOK_EOF) break;
    }
    free(s.pend.items);
    if (!o.changed) {
        strbuf_free(&o.code);
        free(o.toks.items);
        free(o.offs);
        return;
    }
    if (!o.code.data) strbuf_add(&o.code, "", 0);
    for (size_t i = 0; i < o.toks.count; i++) {
        o.toks.items[i].start = o.code.data + o.offs[i];
    }
    free(o.offs);
    strbuf_free(&f->code);
    token_list_free(&f->tokens);
    f->code = o.code;
    f->tokens = o.toks;
}
#line 1024 "src/expand.c-l"
int expand_macros(cl_file_t **files, size_t n) {
    // (to compare with the C compiler's own expansion: tests/run.sh)
    if (getenv("CLC_NO_EXPAND")) return 1;
    table_t tab = {0};
    for (size_t k = 0; k < n; k++) {
        scan_file(&tab, files[k], 0);
        for (size_t h = 0; h < files[k]->header_count; h++) {
            scan_file(&tab, files[k]->headers[h], 1);
        }
    }
    decide(&tab);
    int ok = 1;
    for (size_t k = 0; ok && tab.usable && k < n; k++) {
        cl_file_t *f = files[k];
        if (!uses_any(&tab, f)) continue;
        const char *before = f->code.data;
        expand_file(&tab, f);
        // a macro can make a module's name: m.f with m an argument
        if (f->code.data != before) ok = merge_module_names(f);
    }
    for (size_t i = 0; i < tab.count; i++) free(tab.items[i].defs);
    free(tab.items);
    free(tab.slots);
    return ok;
}
