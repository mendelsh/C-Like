#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>

#line 1 "src/types.c-l"
// Receivers: x.name(args) -> cl_module_<m>_name(x, args) when x's type
// is a type of module m. x can be any expression whose type the
// compiler can work out (see expr_type below).
//
// $ operators work the same way: a $set b -> cl_module_<m>_set(a, b),
// $lsb a -> cl_module_<m>_lsb(a), m from the type of a.

#include "types.h"
#line 10 "src/types.c-l"
#include <stdio.h>
#line 11 "src/types.c-l"
#include <stdlib.h>
#line 12 "src/types.c-l"
#include <string.h>
#line 14 "src/types.c-l"
#include "ctypes.h"
#line 15 "src/types.c-l"
#include "generics.h"
#line 16 "src/types.c-l"
#include "module.h"
#line 17 "src/types.c-l"
#include "parser.h"
#line 18 "src/types.c-l"
#include "platform.h"
#line 19 "src/types.c-l"
#include "typeinfo.h"
#line 20 "src/types.c-l"
#include "typetree.h"

#line 234 "src/types.c-l"
// ------------------------------------------------------------------
// The walk: variables in scope, types of expressions
// ------------------------------------------------------------------

typedef struct {
    size_t tok;          // the variable's name token
    const type_t *type;
} var_t;
#line 243 "src/types.c-l"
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
    const type_t *inner_types[16];
    size_t inner_count;
    // calls whose result goes into a known type (int x = f(), x = f(),
    // return f(), g(f())): a generic's types not given by its arguments
    // come from there. Reset for each top-level item.
    const node_t **want_node;
    const type_t **want_type;
    size_t want_count;
    size_t want_cap;
} walker_t;
#line 646 "src/types.c-l"
typedef struct {
    int k;               // which type name
    const type_t *type;  // what it is here
} binding_t;
#line 1469 "src/types.c-l"
// A text for the C output with types in it: (T)100, (int[]){1, 2}. A
// type is kept as a tree (in the text: a mark, see CL_TYPE_MARK), since
// inside a generic it is written for each version's copy.
typedef struct {
    strbuf_t text;
    const type_t *types[26];
    size_t count;
} ttext_t;
#line 26 "src/types.c-l"
static void *grow(void *items, size_t *cap, size_t item_size);
#line 36 "src/types.c-l"
static int is_punct(const token_t *t, const char *text);
#line 40 "src/types.c-l"
static int is_name(const token_t *t, const char *text);
#line 44 "src/types.c-l"
static int same_text(const token_t *a, const token_t *b);
#line 48 "src/types.c-l"
static int is_open(const token_t *t);
#line 52 "src/types.c-l"
static int is_close(const token_t *t);
#line 56 "src/types.c-l"
static size_t match(const token_t *toks, size_t open);
#line 65 "src/types.c-l"
static void error_at(const cl_file_t *f, size_t i, const char *msg);
#line 73 "src/types.c-l"
static int find_part(const token_t *toks, size_t first, size_t close,
                     size_t tok, int semi, size_t *pfirst, size_t *pend);
#line 100 "src/types.c-l"
static int find_item(const cl_file_t *g, const token_t *t, const node_t **item,
                     size_t *name);
#line 128 "src/types.c-l"
static int module_find_item(const cl_file_t *m, const token_t *t,
                            const node_t **item, size_t *name,
                            const cl_file_t **owner);
#line 142 "src/types.c-l"
static const type_t *item_type(const cl_file_t *g, const node_t *item, size_t name,
                               int want_function);
#line 154 "src/types.c-l"
static const type_t *function_type(const cl_file_t *g, const node_t *item, size_t name);
#line 164 "src/types.c-l"
static int module_item(const cl_file_t *f, size_t i, const cl_file_t **m,
                       const node_t **item, size_t *name);
#line 196 "src/types.c-l"
static int plain_item(const cl_file_t *f, size_t i, const cl_file_t **g,
                      const node_t **item, size_t *name);
#line 221 "src/types.c-l"
static int param_part(const token_t *toks, const node_t *func, size_t param,
                      size_t *first, size_t *end);
#line 228 "src/types.c-l"
static const type_t *param_type(const cl_file_t *g, const node_t *func, size_t param);
#line 270 "src/types.c-l"
static void want(walker_t *w, const node_t *n, const type_t *t);
#line 284 "src/types.c-l"
static const type_t *wanted(const walker_t *w, const node_t *n);
#line 291 "src/types.c-l"
static void add_var(walker_t *w, size_t tok, const type_t *type);
#line 298 "src/types.c-l"
static const var_t *find_var(const walker_t *w, const token_t *name);
#line 305 "src/types.c-l"
static void error_w(walker_t *w, size_t i, const char *msg);
#line 310 "src/types.c-l"
static const type_t *expr_type(walker_t *w, const node_t *n);
#line 311 "src/types.c-l"
static int work_out(walker_t *w, const cl_file_t *owner, const node_t *def,
                    const node_t *const *args, size_t nargs, int receiver,
                    size_t err_tok, const type_t **types, int report,
                    const type_t *target);
#line 315 "src/types.c-l"
static const type_t *generic_return_type(const cl_file_t *owner, const node_t *def,
                                         const type_t *const *types);
#line 320 "src/types.c-l"
static int enum_in(const cl_file_t *g, const char *name, size_t len);
#line 347 "src/types.c-l"
static int is_enum_constant(const cl_file_t *f, size_t i);
#line 387 "src/types.c-l"
static const type_t *typedef_step(const type_t *t);
#line 398 "src/types.c-l"
static const node_t *module_function(const type_t **xt, const token_t *name,
                                     const node_t **gdef,
                                     const cl_file_t **owner);
#line 427 "src/types.c-l"
static const type_t *as_module_type(const type_t *t);
#line 435 "src/types.c-l"
static int returns_first_param(const cl_file_t *g, const node_t *func);
#line 437 "src/types.c-l"
int receiver_target(const type_t *xt, const token_t *name, strbuf_t *cname,
                    const type_t **pt, int *gives_back);
#line 455 "src/types.c-l"
static const node_t *method_of(walker_t *w, const node_t *callee,
                               const type_t **xt, const node_t **gdef,
                               const cl_file_t **owner);
#line 467 "src/types.c-l"
static token_t op_name(const token_t *op);
#line 475 "src/types.c-l"
static const node_t *op_function(walker_t *w, const node_t *n, const type_t **xt,
                                 const node_t **gdef, const cl_file_t **owner);
#line 488 "src/types.c-l"
static int is_integer(base_t b);
#line 492 "src/types.c-l"
static int is_arith(base_t b);
#line 498 "src/types.c-l"
static base_t arith_base(const type_t *t);
#line 504 "src/types.c-l"
static int rank(base_t b);
#line 517 "src/types.c-l"
static base_t promote(base_t b);
#line 525 "src/types.c-l"
static base_t unsigned_of(base_t b);
#line 535 "src/types.c-l"
static base_t usual(base_t a, base_t b);
#line 558 "src/types.c-l"
static const type_t *keep_name(base_t r, const type_t *a, const type_t *b);
#line 572 "src/types.c-l"
static int is_zero(const walker_t *w, const node_t *n);
#line 579 "src/types.c-l"
static int is_type_param(const walker_t *w, const type_t *t);
#line 583 "src/types.c-l"
static const type_t *binary_type(walker_t *w, const node_t *n, const token_t *op);
#line 623 "src/types.c-l"
// ------------------------------------------------------------------
// Generics: working out T from the arguments
// ------------------------------------------------------------------

static void expr_text(walker_t *w, const node_t *n, char *buf, size_t size);
#line 630 "src/types.c-l"
static int plain_number(const walker_t *w, const node_t *n, size_t *tok,
                        int *negative);
#line 644 "src/types.c-l"
static void error_w(walker_t *w, size_t i, const char *msg);
#line 653 "src/types.c-l"
static const type_t *with_depth(const type_t *a, int n);
#line 663 "src/types.c-l"
static int match_type(const cl_file_t *g, const node_t *def, const type_t *p,
                      const type_t *a, binding_t *b, size_t *n);
#line 733 "src/types.c-l"
static void example_type(walker_t *w, char *buf, size_t size);
#line 752 "src/types.c-l"
static int work_out(walker_t *w, const cl_file_t *owner, const node_t *def,
                    const node_t *const *args, size_t nargs, int receiver,
                    size_t err_tok, const type_t **types, int report,
                    const type_t *target);
#line 951 "src/types.c-l"
static int generic_call(walker_t *w, const node_t *n, const cl_file_t **owner,
                        const node_t **def, const type_t **types, int report);
#line 970 "src/types.c-l"
static const type_t *generic_return_type(const cl_file_t *owner, const node_t *def,
                                         const type_t *const *types);
#line 978 "src/types.c-l"
static const type_t *op_result_type(walker_t *w, const node_t *n);
#line 997 "src/types.c-l"
static const type_t *macro_constant_type(const token_t *t);
#line 1052 "src/types.c-l"
static const type_t *version_function_type(walker_t *w, const node_t *n);
#line 1064 "src/types.c-l"
static const type_t *expr_type(walker_t *w, const node_t *n);
#line 1210 "src/types.c-l"
static int has_address(const walker_t *w, const node_t *n);
#line 1230 "src/types.c-l"
static const char *tok_text(walker_t *w, size_t i, size_t *len);
#line 1240 "src/types.c-l"
static void wrap_token(walker_t *w, size_t i, const char *before,
                       const char *after);
#line 1252 "src/types.c-l"
static void set_token(walker_t *w, size_t i, const char *text);
#line 1261 "src/types.c-l"
static void expr_text(walker_t *w, const node_t *n, char *buf, size_t size);
#line 1277 "src/types.c-l"
// The start of a call to module function func (named nt, in module m)
// with x (of type xt) as its first argument: checks the first
// parameter's type, adds & or * as needed, and writes
// "cl_module_m_name(" + &/* + x on x's tokens. `use` is how the call
// looks in the source, for messages ("b.set(...)", "b $set ...").
// Returns 0 on error.
static int start_call_2(walker_t *w, const cl_file_t *m, const char *cname,
                        const type_t *pt, const token_t *nt, const node_t *x,
                        const type_t *xt, size_t err_tok, const char *use,
                        const node_t *inner_def, const cl_file_t *inner_owner,
                        const type_t *const *inner_types, size_t inner_count,
                        const char *lead);
#line 1293 "src/types.c-l"
static int start_call(walker_t *w, const cl_file_t *m, const char *cname,
                      const type_t *pt, const token_t *nt, const node_t *x,
                      const type_t *xt, size_t err_tok, const char *use,
                      const char *lead);
#line 1309 "src/types.c-l"
static int start_call_2(walker_t *w, const cl_file_t *m, const char *cname,
                        const type_t *pt, const token_t *nt, const node_t *x,
                        const type_t *xt, size_t err_tok, const char *use,
                        const node_t *inner_def, const cl_file_t *inner_owner,
                        const type_t *const *inner_types, size_t inner_count,
                        const char *lead);
#line 1381 "src/types.c-l"
static int call_target(walker_t *w, const cl_file_t *m, const node_t *func,
                       const node_t *gdef, const token_t *nt,
                       const node_t *const *args, size_t nargs, size_t err_tok,
                       strbuf_t *cname, const type_t **pt);
#line 1416 "src/types.c-l"
static const node_t *defaults_in(const cl_file_t *g, const token_t *t,
                                 const cl_file_t **owner);
#line 1436 "src/types.c-l"
static const node_t *call_defaults(walker_t *w, const node_t *callee,
                                   const cl_file_t **owner);
#line 1478 "src/types.c-l"
static void tt_add(ttext_t *t, const char *s);
#line 1482 "src/types.c-l"
static void tt_type(ttext_t *t, const type_t *type);
#line 1496 "src/types.c-l"
static void wrap_typed(walker_t *w, size_t tok, const ttext_t *before,
                       const ttext_t *after);
#line 1515 "src/types.c-l"
static const node_t *typed_node_at(const node_t *n, size_t tok);
#line 1530 "src/types.c-l"
static const type_t *version_as_type(const cl_file_t *g, const node_t *n,
                                     const node_t *gdef,
                                     const type_t *const *types);
#line 1558 "src/types.c-l"
static void default_text(const cl_file_t *g, const node_t *d,
                         const node_t *gdef, const type_t *const *types,
                         ttext_t *out);
#line 1591 "src/types.c-l"
static int defaults_text(walker_t *w, const node_t *d, const cl_file_t *g,
                         const node_t *gdef, const type_t *const *gtypes,
                         size_t nargs, size_t err_tok, ttext_t *out);
#line 1615 "src/types.c-l"
static void fill_defaults(walker_t *w, const node_t *call);
#line 1635 "src/types.c-l"
// x.set(3)  ->  cl_module_m_set(&x, 3)
static const type_t *param_at(const cl_file_t *g, size_t name, size_t j);
#line 1637 "src/types.c-l"
static void slice_from(walker_t *w, const node_t *arg, const type_t *st, int brace);
#line 1638 "src/types.c-l"
static void range_c_text(walker_t *w, size_t first, size_t last, strbuf_t *b);
#line 1642 "src/types.c-l"
static int returns_param(const token_t *toks, const node_t *n, const token_t *p,
                         size_t *count);
#line 1661 "src/types.c-l"
static int returns_first_param(const cl_file_t *g, const node_t *func);
#line 1670 "src/types.c-l"
static void receiver_call(walker_t *w, const node_t *call);
#line 1773 "src/types.c-l"
static void operator_call(walker_t *w, const node_t *n);
#line 1877 "src/types.c-l"
static void dot_on_pointer(walker_t *w, const node_t *n);
#line 1901 "src/types.c-l"
static void generic_call_rewrite(walker_t *w, const node_t *n);
#line 1925 "src/types.c-l"
static const char *check_args(void);
#line 1930 "src/types.c-l"
static void range_c_text(walker_t *w, size_t first, size_t last, strbuf_t *b);
#line 1944 "src/types.c-l"
static void slice_helper_at(walker_t *w, const char *helper, const type_t *elem,
                            size_t tok);
#line 1961 "src/types.c-l"
static void slice_index_rewrite(walker_t *w, const node_t *n);
#line 1982 "src/types.c-l"
static void slice_rewrite(walker_t *w, const node_t *n);
#line 2054 "src/types.c-l"
static void slice_from(walker_t *w, const node_t *arg, const type_t *st, int brace);
#line 2098 "src/types.c-l"
static void slice_from_list(walker_t *w, const node_t *list, const type_t *st);
#line 2153 "src/types.c-l"
static const type_t *param_at(const cl_file_t *g, size_t name, size_t j);
#line 2171 "src/types.c-l"
static void slice_args(walker_t *w, const node_t *n);
#line 2199 "src/types.c-l"
static void slice_decl_values(walker_t *w, const node_t *n);
#line 2230 "src/types.c-l"
static int is_compound_assign(const token_t *op);
#line 2242 "src/types.c-l"
static int may_take_no_room(walker_t *w, const type_t *t);
#line 2252 "src/types.c-l"
static void room_member(walker_t *w, node_t *n);
#line 2262 "src/types.c-l"
static void room_list(walker_t *w, node_t *list, const type_t *st);
#line 2316 "src/types.c-l"
static void want_decl_values(walker_t *w, const node_t *n);
#line 2335 "src/types.c-l"
static void want_args(walker_t *w, const node_t *n);
#line 2350 "src/types.c-l"
static void visit_node(walker_t *w, const node_t *n);
#line 2353 "src/types.c-l"
static int is_value(const node_t *n);
#line 2360 "src/types.c-l"
static void print_type(walker_t *w, const node_t *n);
#line 2371 "src/types.c-l"
static void visit(walker_t *w, const node_t *n);
#line 2381 "src/types.c-l"
static void visit_node(walker_t *w, const node_t *n);
#line 2524 "src/types.c-l"
void print_types(cl_file_t *f);
#line 2533 "src/types.c-l"
int type_rewrites(cl_file_t *f);
#line 22 "src/types.c-l"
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
#line 36 "src/types.c-l"
static int is_punct(const token_t *t, const char *text) {
    return t->kind == TOK_PUNCT && tok_is(t, text);
}
#line 40 "src/types.c-l"
static int is_name(const token_t *t, const char *text) {
    return t->kind == TOK_NAME && tok_is(t, text);
}
#line 44 "src/types.c-l"
static int same_text(const token_t *a, const token_t *b) {
    return a->len == b->len && memcmp(a->start, b->start, a->len) == 0;
}
#line 48 "src/types.c-l"
static int is_open(const token_t *t) {
    return is_punct(t, "(") || is_punct(t, "[") || is_punct(t, "{");
}
#line 52 "src/types.c-l"
static int is_close(const token_t *t) {
    return is_punct(t, ")") || is_punct(t, "]") || is_punct(t, "}");
}
#line 56 "src/types.c-l"
static size_t match(const token_t *toks, size_t open) {
    int depth = 0;
    for (size_t i = open;; i++) {
        if (toks[i].kind == TOK_EOF) return i;
        if (is_open(&toks[i])) depth++;
        if (is_close(&toks[i]) && --depth == 0) return i;
    }
}
#line 65 "src/types.c-l"
static void error_at(const cl_file_t *f, size_t i, const char *msg) {
    const token_t *t = &f->tokens.items[i];
    fprintf(stderr, "%s:%u:%u: error: %s\n", f->path, t->line, t->col, msg);
    macro_note(f->path, t);
}
#line 71 "src/types.c-l"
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
#line 94 "src/types.c-l"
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
#line 127 "src/types.c-l"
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
#line 140 "src/types.c-l"
// The type of the top-level item `name` (declared by `item`) in g: a
// function gives its return type, a variable its type.
static const type_t *item_type(const cl_file_t *g, const node_t *item, size_t name,
                               int want_function) {
    const token_t *toks = g->tokens.items;
    int is_function = item->kind == NODE_FUNC || is_punct(&toks[name + 1], "(");
    if (is_function != want_function) return NULL;
    const type_t *t = type_of_item(g, item, name);
    if (!t || !is_function) return t;
    return t->kind == TY_FUNC ? t->elem : NULL;
}
#line 152 "src/types.c-l"
// The type of function `name` (item of g) used as a value: a pointer to
// it, void (*)(int). NULL if it is not a function.
static const type_t *function_type(const cl_file_t *g, const node_t *item, size_t name) {
    const token_t *toks = g->tokens.items;
    int is_function = item->kind == NODE_FUNC || is_punct(&toks[name + 1], "(");
    if (!is_function) return NULL;
    const type_t *t = type_of_item(g, item, name);
    return t && t->kind == TY_FUNC ? ty_pointer(t) : NULL;
}
#line 162 "src/types.c-l"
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
#line 194 "src/types.c-l"
// A top-level item named by token i (no module prefix) in f or one of
// its C headers: sets *g and the item. Returns 0 if none.
static int plain_item(const cl_file_t *f, size_t i, const cl_file_t **g,
                      const node_t **item, size_t *name) {
    const token_t *t = &f->tokens.items[i];
    if (module_c_name(f, i)) return 0;               // a module name
    int c_only = f->c_global && f->c_global[i];      // c.free: only C's
    token_t bare;
    if (c_only) {                                    // its name: free
        const char *dot = memchr(t->start, '.', t->len);
        bare = *t;
        bare.len -= (size_t)(dot + 1 - t->start);
        bare.start = dot + 1;
        t = &bare;
    }
    for (size_t k = 0; k < seen_count(f); k++) {
        const cl_file_t *h = seen_file(f, k);
        if (c_only && !h->is_header) continue;
        if (plain_names_in(f, h) && find_item(h, t, item, name)) {
            *g = h;
            return 1;
        }
    }
    return 0;
}
#line 220 "src/types.c-l"
// The parameters' part holding token `param` in function func of g.
static int param_part(const token_t *toks, const node_t *func, size_t param,
                      size_t *first, size_t *end) {
    size_t open = func->name + 1;
    if (!is_punct(&toks[open], "(")) return 0;
    return find_part(toks, open + 1, match(toks, open), param, 0, first, end);
}
#line 228 "src/types.c-l"
static const type_t *param_type(const cl_file_t *g, const node_t *func, size_t param) {
    size_t first, end;
    if (!param_part(g->tokens.items, func, param, &first, &end)) return NULL;
    return type_read_param(g, first, end);
}
#line 269 "src/types.c-l"
// The value n goes into type t: kept if n is a call (in ( ) or not).
static void want(walker_t *w, const node_t *n, const type_t *t) {
    while (n && n->kind == NODE_PAREN && n->kid_count == 1) n = n->kids[0];
    if (!n || n->kind != NODE_CALL || !t) return;
    if (w->want_count == w->want_cap) {
        size_t cap = w->want_cap;
        w->want_node = grow(w->want_node, &cap, sizeof *w->want_node);
        w->want_type = grow(w->want_type, &w->want_cap, sizeof *w->want_type);
    }
    w->want_node[w->want_count] = n;
    w->want_type[w->want_count] = t;
    w->want_count++;
}
#line 283 "src/types.c-l"
// The type call n's result goes into, or NULL.
static const type_t *wanted(const walker_t *w, const node_t *n) {
    for (size_t i = w->want_count; i > 0; i--) {
        if (w->want_node[i - 1] == n) return w->want_type[i - 1];
    }
    return NULL;
}
#line 291 "src/types.c-l"
static void add_var(walker_t *w, size_t tok, const type_t *type) {
    if (w->count == w->cap) w->vars = grow(w->vars, &w->cap, sizeof *w->vars);
    w->vars[w->count].tok = tok;
    w->vars[w->count].type = type;
    w->count++;
}
#line 298 "src/types.c-l"
static const var_t *find_var(const walker_t *w, const token_t *name) {
    for (size_t i = w->count; i > 0; i--) {
        if (same_text(&w->toks[w->vars[i - 1].tok], name)) return &w->vars[i - 1];
    }
    return NULL;
}
#line 305 "src/types.c-l"
static void error_w(walker_t *w, size_t i, const char *msg) {
    if (!w->failed) error_at(w->f, i, msg);
    w->failed = 1;
}
#line 318 "src/types.c-l"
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
#line 345 "src/types.c-l"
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
#line 374 "src/types.c-l"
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

// t with the typedef under its * taken one step: word.w -> num.t.
// NULL if that is no typedef.
static const type_t *typedef_step(const type_t *t) {
    if (type_is_pointer_like(t) && !type_is_function_pointer(t)) {
        const type_t *e = typedef_step(t->elem);
        if (!e) return NULL;
        type_t *c = ty_copy(t);
        c->elem = (type_t *)e;
        return c;
    }
    return type_is_typedef_name(t) ? type_typedef(t) : NULL;
}
#line 398 "src/types.c-l"
static const node_t *module_function(const type_t **xt, const token_t *name,
                                     const node_t **gdef,
                                     const cl_file_t **owner) {
    const type_t *first = *xt;
    for (int step = 0; step < 8; step++) {
        *gdef = NULL;
        const cl_file_t *m = type_under(*xt)->def_file;
        const node_t *item;
        size_t tok;
        if (module_find_item(m, name, &item, &tok, owner) &&
            item->kind == NODE_FUNC) {
            return item;
        }
        const node_t *def = generic_in(m, name, 0, owner);
        if (def) {
            *gdef = def;
            return def->kids[0];
        }
        const type_t *u = typedef_step(*xt);     // the typedef's type
        while (u && !type_is_module_type(u)) u = typedef_step(u);
        if (!u) break;
        *xt = u;
    }
    *xt = first;
    return NULL;
}
#line 425 "src/types.c-l"
// t, or the module type a typedef of this file stands for (typedef
// [int]list.List ints;  ->  [int]list.List), or NULL if neither.
static const type_t *as_module_type(const type_t *t) {
    for (int step = 0; t && step < 8; step++) {
        if (type_is_module_type(t)) return t;
        t = typedef_step(t);
    }
    return NULL;
}
#line 437 "src/types.c-l"
int receiver_target(const type_t *xt, const token_t *name, strbuf_t *cname,
                    const type_t **pt, int *gives_back) {
    const type_t *t = as_module_type(xt);
    if (!t) return 0;
    const node_t *gdef;
    const cl_file_t *fo;
    const node_t *func = module_function(&t, name, &gdef, &fo);
    if (!func || gdef) return 0;
    const cl_file_t *m = type_under(t)->def_file;
    strbuf_add_str(cname, "cl_module_");
    strbuf_add_str(cname, m->c_module);
    strbuf_add_str(cname, "_");
    strbuf_add(cname, name->start, name->len);
    *pt = func->name_count ? param_type(fo, func, func->names[0]) : NULL;
    *gives_back = returns_first_param(fo, func);
    return *pt != NULL;
}
#line 455 "src/types.c-l"
static const node_t *method_of(walker_t *w, const node_t *callee,
                               const type_t **xt, const node_t **gdef,
                               const cl_file_t **owner) {
    *gdef = NULL;
    if (callee->kind != NODE_MEMBER) return NULL;
    const node_t *x = callee->kids[0];       // can be bitset.all too
    *xt = as_module_type(expr_type(w, x));   // p->set() is the same as p.set()
    if (!*xt) return NULL;
    return module_function(xt, &w->toks[callee->name], gdef, owner);
}
#line 466 "src/types.c-l"
// The name of a $ operator's function: "$set" -> "set".
static token_t op_name(const token_t *op) {
    token_t t = *op;
    t.start++;
    t.len--;
    return t;
}
#line 474 "src/types.c-l"
// a $set b  /  $lsb a: the module function, or NULL (*xt: a's type).
static const node_t *op_function(walker_t *w, const node_t *n, const type_t **xt,
                                 const node_t **gdef, const cl_file_t **owner) {
    *gdef = NULL;
    *xt = as_module_type(expr_type(w, n->kids[0]));
    if (!*xt) return NULL;
    token_t name = op_name(&w->toks[n->op]);
    return module_function(xt, &name, gdef, owner);
}
#line 484 "src/types.c-l"
// ------------------------------------------------------------------
// C's arithmetic rules (C11 6.3.1)
// ------------------------------------------------------------------

static int is_integer(base_t b) {
    return b >= T_BOOL && b <= T_ULLONG;
}
#line 492 "src/types.c-l"
static int is_arith(base_t b) {
    return b >= T_BOOL && b <= T_LDOUBLE;
}
#line 496 "src/types.c-l"
// The base type for arithmetic, or T_UNKNOWN (a pointer, a struct, an
// enum variable — gcc and MSVC differ there — or not known).
static base_t arith_base(const type_t *t) {
    t = type_real(t);
    return t && t->kind == TY_BASE && is_arith(t->base) ? t->base : T_UNKNOWN;
}
#line 503 "src/types.c-l"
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
#line 515 "src/types.c-l"
// Integer promotion: types smaller than int become int (or unsigned int
// if int can't hold all their values). T_UNKNOWN if sizes are not known.
static base_t promote(base_t b) {
    if (!is_integer(b) || rank(b) >= 3) return b;
    int size = base_size(b), int_size = base_size(T_INT);
    if (!size || !int_size) return T_UNKNOWN;
    if (size < int_size || base_signed(b)) return T_INT;
    return T_UINT;                     // e.g. unsigned short as big as int
}
#line 525 "src/types.c-l"
static base_t unsigned_of(base_t b) {
    switch (b) {
    case T_INT:   return T_UINT;
    case T_LONG:  return T_ULONG;
    case T_LLONG: return T_ULLONG;
    default:      return b;
    }
}
#line 534 "src/types.c-l"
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
#line 555 "src/types.c-l"
// The result type with base r: keeps a typedef's name when the result is
// exactly that type (size_t n; n + 1 -> size_t; bitset.t b; b | 1 ->
// bitset.t), else the plain type (int, unsigned long, ...).
static const type_t *keep_name(base_t r, const type_t *a, const type_t *b) {
    if (r == T_UNKNOWN) return NULL;
    const type_t *both[2] = {a, b};
    for (int i = 0; i < 2; i++) {
        const type_t *t = both[i];
        if (t && t->kind == TY_BASE && (t->def_file || t->text || type_name_token(t)) &&
            arith_base(t) == r) {
            return t;
        }
    }
    return ty_base(r);
}
#line 571 "src/types.c-l"
// Is n the number 0 (a null pointer in  p ? q : 0 )?
static int is_zero(const walker_t *w, const node_t *n) {
    while (n->kind == NODE_PAREN) n = n->kids[0];
    return n->kind == NODE_NUMBER && tok_is(&w->toks[n->first], "0");
}
#line 577 "src/types.c-l"
// The type of a op b (binary operators, not = , $ <<<).
// Is t one of the type names (T) of the generic being walked?
static int is_type_param(const walker_t *w, const type_t *t) {
    return w->in_generic && t && t->kind == TY_PARAM;
}
#line 583 "src/types.c-l"
static const type_t *binary_type(walker_t *w, const node_t *n, const token_t *op) {
    // comparisons and logic: always int
    static const char *to_int[] = {"<", ">", "<=", ">=", "==", "!=", "&&", "||"};
    for (size_t i = 0; i < sizeof to_int / sizeof to_int[0]; i++) {
        if (tok_is(op, to_int[i])) return ty_base(T_INT);
    }

    const type_t *a = expr_type(w, n->kids[0]);
    const type_t *b = expr_type(w, n->kids[1]);

    // Inside a generic: T op T and T op 1 are T. In C, n - 1 with a char
    // n would be an int, but passing it on (fact(n - 1)) turns it back
    // into T: the same as writing [T]fact(n - 1).
    int ta = is_type_param(w, a), tb = is_type_param(w, b);
    if (ta && (tb ? type_same(a, b, 0) : is_arith(arith_base(b)))) return a;
    if (tb && !ta && is_arith(arith_base(a)) &&
        !tok_is(op, "<<") && !tok_is(op, ">>")) {
        return b;
    }

    if (tok_is(op, "<<") || tok_is(op, ">>")) {      // the left side, promoted
        base_t l = arith_base(a);
        if (!is_integer(l)) return NULL;
        return keep_name(promote(l), a, NULL);
    }
    if (tok_is(op, "+") || tok_is(op, "-")) {
        // pointers: p + 1, 1 + p, p - 1 are pointers; p - q is ptrdiff_t
        int pa = type_depth(a) > 0, pb = type_depth(b) > 0;
        if (pa && pb && tok_is(op, "-")) return type_from_ctype(std_type_of(STD_PTRDIFF_T));
        if (pa && !pb) return type_decay(a);
        if (pb && !pa && tok_is(op, "+")) return type_decay(b);
    }
    base_t ab = arith_base(a), bb = arith_base(b);
    if ((tok_is(op, "%") || tok_is(op, "&") || tok_is(op, "|") || tok_is(op, "^")) &&
        (!is_integer(ab) || !is_integer(bb))) {
        return NULL;                                 // integers only
    }
    return keep_name(usual(ab, bb), a, b);           // + - * / % & | ^
}
#line 629 "src/types.c-l"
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
#line 651 "src/types.c-l"
// a with n * on its base instead of its own (x.push(5): x adapts with &
// or *, so its * don't have to match the parameter's).
static const type_t *with_depth(const type_t *a, int n) {
    for (int d = type_depth(a); d > 0; d--) a = type_pointee(a);
    for (int i = 0; i < n && a; i++) a = ty_pointer(a);
    return a;
}
#line 659 "src/types.c-l"
// Matches parameter type p (written with def's type names) with argument
// type a: T * with int * gives T = int, [T]pair * with [int]pair * gives
// T = int, T[..] with int[..] (or an array of int) gives T = int. Adds
// what it finds to b[]. Returns 0 if a doesn't fit p.
static int match_type(const cl_file_t *g, const node_t *def, const type_t *p,
                      const type_t *a, binding_t *b, size_t *n) {
    int k = type_param_index(g, def, p);
    if (k >= 0) {                                    // T
        if (*n < 2 * MAX_TYPE_PARAMS) {
            b[*n].k = k;
            b[*n].type = type_without_const(a);      // T is never const
            (*n)++;
        }
        return 1;
    }
    if (!type_uses_param(g, def, p)) return 1;
    // [T]Bag with [int]Bag, by name (a generic typedef: before it is
    // looked through; typedef [int]Bag ints; is [int]Bag here)
    if (p->kind == TY_GENERIC) {
        for (int k = 0; a && a->kind != TY_GENERIC && type_is_typedef_name(a) && k < 32; k++) {
            a = type_typedef(a);
        }
    }
    if (p->kind == TY_GENERIC && a && a->kind == TY_GENERIC &&
        a->def_file == p->def_file && a->def_tok == p->def_tok &&
        a->arg_count == p->arg_count) {
        for (size_t i = 0; i < p->arg_count; i++) {
            if (!match_type(g, def, p->args[i], a->args[i], b, n)) return 0;
        }
        return 1;
    }
    if (p->kind == TY_GENERIC && type_is_typedef_name(p)) {
        // [T]view (typedef T view[..]) given an array or int[..]: as T[..]
        const type_t *rp = type_typedef(p);
        return rp && match_type(g, def, rp, a, b, n);
    }
    a = type_real(a);                                     // (a typedef)
    if (!a) return 0;
    switch (p->kind) {
    case TY_POINTER:                                 // T *
    case TY_ARRAY:
        return type_is_pointer_like(a) && match_type(g, def, p->elem, a->elem, b, n);
    case TY_SLICE:                                   // T[..]
        // sum(a) with int a[3]: an array where a slice is wanted
        if (a->kind != TY_SLICE && a->kind != TY_ARRAY) return 0;
        return match_type(g, def, p->elem, a->elem, b, n);
    case TY_GENERIC:                                 // [T]pair
        if (a->kind != TY_GENERIC || a->def_file != p->def_file ||
            a->def_tok != p->def_tok || a->arg_count != p->arg_count) {
            return 0;
        }
        for (size_t i = 0; i < p->arg_count; i++) {
            if (!match_type(g, def, p->args[i], a->args[i], b, n)) return 0;
        }
        return 1;
    case TY_FUNC:                                    // void (*)(T)
        if (a->kind != TY_FUNC || a->param_count != p->param_count ||
            !match_type(g, def, p->elem, a->elem, b, n)) {
            return 0;
        }
        for (size_t i = 0; i < p->param_count; i++) {
            if (!match_type(g, def, type_decay(p->params[i].type),
                            type_decay(a->params[i].type), b, n)) {
                return 0;
            }
        }
        return 1;
    default:
        return 1;
    }
}
#line 731 "src/types.c-l"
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
#line 743 "src/types.c-l"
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
                    size_t err_tok, const type_t **types, int report,
                    const type_t *target) {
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
            const type_t *pat = param_type(f, func, func->names[j]);   // T, [T]pair *
            if (!type_uses_param(f, def, pat)) continue;
            int bare = type_param_index(f, def, pat);
            size_t ntok;
            int negative;
            int number = bare >= 0 && plain_number(w, arg, &ntok, &negative);
            if (number != pass) continue;        // real ones in pass 0
            expr_text(w, arg, xs, sizeof xs);

            if (!number) {
                const type_t *a = expr_type(w, arg);
                strbuf_t pt = {0};
                type_text(pat, &pt);
                if (type_unknown(a)) {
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
                if (receiver && j == 0) a = with_depth(a, type_depth(pat));
                // as a value an array is a pointer (not for T s[..]: an
                // array is its slice there)
                const type_t *rp = type_real(pat);           // (a typedef of T[..])
                if (pat->kind != TY_SLICE && !(rp && rp->kind == TY_SLICE)) a = type_decay(a);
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
                    } else if (!type_same_c(types[k], found[m].type)) {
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
            const type_t *natural = type_from_ctype(literal_type(&w->toks[ntok]));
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
                types[k] = ty_base(usual(arith_base(types[k]), arith_base(natural)));
            }
        }
    }

    // what the arguments don't give, from the type the result goes into:
    // [int]list.t *l = list.make()  (make returns [T]t *: T = int). Only
    // types still missing, or known only from plain numbers (they adapt):
    // int x = max(a, b) keeps T from a and b; double d = max(2, 3) is
    // [double]max.
    if (target && !type_unknown(target)) {
        int missing = 0;
        for (size_t k = 0; k < count; k++) {
            if (!have[k] || type_unknown(types[k]) || from_number[k]) missing = 1;
        }
        const type_t *ret = missing ? item_type(owner, func, func->name, 1) : NULL;
        binding_t found[2 * MAX_TYPE_PARAMS];
        size_t nfound = 0;
        if (ret && match_type(f, def, ret, target, found, &nfound)) {
            for (size_t m = 0; m < nfound; m++) {
                int k = found[m].k;
                if (have[k] && !type_unknown(types[k]) && !from_number[k]) continue;
                types[k] = found[m].type;
                have[k] = 1;
                from_number[k] = 0;
            }
        }
    }

    // inside a #generic module, a call of one of its own items uses the
    // module's types for what the arguments don't say: make(n) in
    // twice() is [K, Hash]make(n)
    const node_t *item = w->f->tree->kids[w->item];
    if (w->in_generic && def->module_generic && item->module_generic &&
        owner == w->f && item->name_count == count) {
        for (size_t k = 0; k < count; k++) {
            if (have[k] && !type_unknown(types[k])) continue;
            type_t *p = ty_base(T_NAMED);
            p->kind = TY_PARAM;
            p->file = p->def_file = w->f;
            p->name = p->first = p->def_tok = item->names[k];
            p->end = p->first + 1;
            p->index = k;
            types[k] = p;
            have[k] = 1;
        }
    }

    // what is still missing, from its default (#generic K, Hash =
    // [K]hash.of): each after the ones before it
    for (size_t k = 0; k < count; k++) {
        if (have[k] && !type_unknown(types[k])) continue;
        int before = 1;
        for (size_t j = 0; j < k; j++) {
            if (!have[j] || type_unknown(types[j])) before = 0;
        }
        const type_t *tmp[MAX_TYPE_PARAMS];
        for (size_t j = 0; j < count; j++) tmp[j] = types[j];
        if (before && def->type_default && def->type_default[k] != NO_TOKEN &&
            generic_defaults(owner, def, tmp, k)) {
            types[k] = tmp[k];                   // (only this one: the ones
            have[k] = 1;                         // after it may be known)
        }
    }

    for (size_t k = 0; k < count; k++) {
        // known, or a named type like T (inside a generic)
        if (have[k] && !type_unknown(types[k])) continue;
        const token_t *tn = &gt[def->names[k]];
        snprintf(msg, sizeof msg, "%.*s: %.*s can't be worked out from the "
                 "arguments or from where the result goes; write which "
                 "version, like [%s]%.*s(...)",
                 (int)gn->len, gn->start, (int)tn->len, tn->start, ex,
                 (int)gn->len, gn->start);
        goto fail;
    }
    return 1;

fail:
    if (report) error_w(w, err_tok, msg);
    return 0;
}
#line 948 "src/types.c-l"
// A generic function's call: [int]max(a, b) or max(a, b) (or list.push,
// a module's). Sets *owner, *def and the types of its type names.
// Returns 0 if n is not one (or T can't be worked out; report: say why).
static int generic_call(walker_t *w, const node_t *n, const cl_file_t **owner,
                        const node_t **def, const type_t **types, int report) {
    if (n->kind != NODE_CALL) return 0;
    const node_t *callee = n->kids[0];
    const token_t *toks = w->toks;

    if (callee->kind == NODE_INSTANCE) {         // [int]max: written out
        *def = generic_lookup(w->f, callee->name, 0, owner);
        return *def && generic_instance_args(w->f, callee, *owner, *def, types, NULL);
    }
    if (callee->kind != NODE_NAME || find_var(w, &toks[callee->first])) return 0;
    *def = generic_lookup(w->f, callee->first, 0, owner);
    if (!*def) return 0;
    return work_out(w, *owner, *def, (const node_t *const *)n->kids + 1,
                    n->kid_count - 1, 0, callee->first, types, report,
                    wanted(w, n));
}
#line 969 "src/types.c-l"
// The return type of a generic call: T replaced by its type.
static const type_t *generic_return_type(const cl_file_t *owner, const node_t *def,
                                         const type_t *const *types) {
    const node_t *func = def->kids[0];
    return type_substitute(owner, def, types, item_type(owner, func, func->name, 1));
}
#line 976 "src/types.c-l"
// a $f b / $f a: the function's result type (generic ones: T worked out
// from a and b).
static const type_t *op_result_type(walker_t *w, const node_t *n) {
    const type_t *xt;
    const node_t *gdef;
    const cl_file_t *fo;
    const node_t *f = op_function(w, n, &xt, &gdef, &fo);
    if (!f) return NULL;
    if (!gdef) return item_type(fo, f, f->name, 1);
    const type_t *mt[MAX_TYPE_PARAMS];
    if (!work_out(w, fo, gdef, (const node_t *const *)n->kids, n->kid_count,
                  1, n->op, mt, 0, NULL)) {
        return NULL;
    }
    return generic_return_type(fo, gdef, mt);
}
#line 993 "src/types.c-l"
// The type of a standard C macro constant (its value is not seen: clc
// reads headers for their types, not their macros): INT_MAX int,
// UINT64_MAX uint64_t, SIZE_MAX size_t, NULL void *, EOF int, ... or
// NULL.
static const type_t *macro_constant_type(const token_t *t) {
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
            return type_from_ctype(std_type(&name));
        }
        const type_t *r = ty_base(table[i].base);
        return table[i].base == T_VOID ? ty_pointer(r) : r;   // NULL
    }
    return NULL;
}
#line 1050 "src/types.c-l"
// The type of [int]max used as a value (a pointer to that version), or
// NULL.
static const type_t *version_function_type(walker_t *w, const node_t *n) {
    const cl_file_t *owner;
    const node_t *def = generic_lookup(w->f, n->name, 0, &owner);
    if (!def) return NULL;
    const node_t *func = def->kids[0];
    if (func->kind != NODE_FUNC) return NULL;
    const type_t *types[MAX_TYPE_PARAMS];
    if (!generic_instance_args(w->f, n, owner, def, types, NULL)) return NULL;
    return type_substitute(owner, def, types, function_type(owner, func, func->name));
}
#line 1063 "src/types.c-l"
// The type of expression n, if it can be worked out (NULL if not).
static const type_t *expr_type(walker_t *w, const node_t *n) {
    const token_t *toks = w->toks;
    const type_t *t = NULL;

    switch (n->kind) {
    case NODE_NUMBER:
    case NODE_CHAR:
    case NODE_STRING:
        return type_from_ctype(literal_type(&toks[n->first]));
    case NODE_SIZEOF:                                // sizeof x: size_t
        return type_from_ctype(std_type_of(STD_SIZE_T));
    case NODE_NAME: {
        const var_t *v = find_var(w, &toks[n->first]);
        if (v) return v->type;
        const cl_file_t *m;
        const node_t *item;
        size_t name;
        if (module_item(w->f, n->first, &m, &item, &name) ||
            plain_item(w->f, n->first, &m, &item, &name)) {   // a global
            const type_t *g = item_type(m, item, name, 0);
            if (type_unknown(g)) g = function_type(m, item, name);
            return g;                            // show: void (*)(int)
        }
        if (is_enum_constant(w->f, n->first)) return ty_base(T_INT);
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
        const type_t *gtypes[MAX_TYPE_PARAMS];
        if (generic_call(w, n, &gowner, &def, gtypes, 0)) {   // max(a, b)
            return generic_return_type(gowner, def, gtypes);
        }
        const type_t *xt;
        const node_t *mdef;
        const cl_file_t *mo;
        const node_t *method = method_of(w, callee, &xt, &mdef, &mo);
        if (method && mdef) {                        // nums.push(5): generic
            const type_t *mt[MAX_TYPE_PARAMS];
            const node_t *margs[64];
            size_t na = 0;
            margs[na++] = callee->kids[0];
            for (size_t i = 1; i < n->kid_count && na < 64; i++) margs[na++] = n->kids[i];
            if (!work_out(w, mo, mdef, margs, na, 1, callee->name, mt, 0, NULL)) return t;
            return generic_return_type(mo, mdef, mt);
        }
        if (method) return item_type(mo, method, method->name, 1);

        const cl_file_t *m;
        const node_t *item;
        size_t name;
        if (callee->kind == NODE_NAME && !find_var(w, &toks[callee->first])) {
            if (module_item(w->f, callee->first, &m, &item, &name)) {
                return item_type(m, item, name, 1);
            }
            if (plain_item(w->f, callee->first, &m, &item, &name)) {
                return item_type(m, item, name, 1);  // a function in f or a header
            }
            return t;
        }
        // through a function pointer: fp(1), o.run(3), table[0](x)
        t = type_real(expr_type(w, callee));
        if (t && t->kind == TY_POINTER) t = type_real(t->elem);
        return t && t->kind == TY_FUNC ? t->elem : NULL;
    }
    case NODE_MEMBER: {
        const type_t *x = expr_type(w, n->kids[0]);
        int arrow = is_punct(&toks[n->op], "->");
        // p->x and p.x (p a pointer), or s.x
        int d = type_depth(x);
        if (arrow ? d != 1 : d > 1) return t;
        return type_field(d ? type_pointee(x) : x, &toks[n->name]);
    }
    case NODE_INDEX:
        t = expr_type(w, n->kids[0]);
        if (type_is_slice(t)) return type_slice_elem(t);       // s[i]
        return type_pointee(t);
    case NODE_SLICE:                                 // a[2..5]: elem[..]
        t = expr_type(w, n->kids[0]);
        if (type_is_slice(t)) return t;
        return type_slice(type_pointee(t));
    case NODE_UNARY:
        if (toks[n->op].kind == TOK_OPNAME) {          // $lsb a
            return op_result_type(w, n);
        }
        t = expr_type(w, n->kids[0]);
        // &show and *show are still the function
        if (type_is_function_pointer(t) && (is_punct(&toks[n->op], "*") ||
                                       is_punct(&toks[n->op], "&"))) {
            return t;
        }
        if (is_punct(&toks[n->op], "*")) return type_pointee(t);
        if (is_punct(&toks[n->op], "&")) return type_unknown(t) ? NULL : ty_pointer(t);
        if (is_punct(&toks[n->op], "!")) return ty_base(T_INT);
        if (is_punct(&toks[n->op], "++") || is_punct(&toks[n->op], "--")) return t;
        {
            // + - ~ : promoted (~ only for integers)
            base_t b = arith_base(t);
            if (is_punct(&toks[n->op], "~") && !is_integer(b)) return NULL;
            return keep_name(promote(b), t, NULL);
        }
    case NODE_POSTFIX:                               // x++  x--
        return expr_type(w, n->kids[0]);
    case NODE_CAST:
    case NODE_COMPOUND: {
        const node_t *type = n->kids[0];
        return type_written(w->f, type->first, type->last + 1);
    }
    case NODE_TERNARY: {
        // c ? a : b: the common type of a and b
        const type_t *a = expr_type(w, n->kids[1]);
        const type_t *b = expr_type(w, n->kids[2]);
        base_t ab = arith_base(a), bb = arith_base(b);
        if (ab != T_UNKNOWN && bb != T_UNKNOWN) return keep_name(usual(ab, bb), a, b);
        if (type_same(a, b, 0)) return a;
        if (type_depth(a) && is_zero(w, n->kids[2])) return a;   // p ? q : 0
        if (type_depth(b) && is_zero(w, n->kids[1])) return b;
        return NULL;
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
#line 1209 "src/types.c-l"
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
#line 1226 "src/types.c-l"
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
#line 1239 "src/types.c-l"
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
#line 1252 "src/types.c-l"
static void set_token(walker_t *w, size_t i, const char *text) {
    strbuf_t b = {0};
    strbuf_add_str(&b, text);
    if (!b.data) strbuf_add(&b, "", 0);
    free(w->f->replace[i]);
    w->f->replace[i] = b.data;
}
#line 1260 "src/types.c-l"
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
#line 1290 "src/types.c-l"
// (call_target's version info for a generic inside a generic is taken out
// of w here, so an error on the way can't leave it behind)
// lead: written before it all (l = , see receiver_call), or NULL.
static int start_call(walker_t *w, const cl_file_t *m, const char *cname,
                      const type_t *pt, const token_t *nt, const node_t *x,
                      const type_t *xt, size_t err_tok, const char *use,
                      const char *lead) {
    if (!cname) cname = "";              // (inside a generic: per version)
    const node_t *inner_def = w->inner_def;
    const cl_file_t *inner_owner = w->inner_owner;
    const type_t *types[16];
    size_t count = w->inner_count;
    for (size_t k = 0; k < count; k++) types[k] = w->inner_types[k];
    w->inner_def = NULL;
    w->inner_count = 0;
    return start_call_2(w, m, cname, pt, nt, x, xt, err_tok, use, inner_def,
                        inner_owner, types, count, lead);
}
#line 1309 "src/types.c-l"
static int start_call_2(walker_t *w, const cl_file_t *m, const char *cname,
                        const type_t *pt, const token_t *nt, const node_t *x,
                        const type_t *xt, size_t err_tok, const char *use,
                        const node_t *inner_def, const cl_file_t *inner_owner,
                        const type_t *const *inner_types, size_t inner_count,
                        const char *lead) {
    const token_t *type_name = &m->tokens.items[type_under(xt)->def_tok];
    char xs[64];
    char msg[400];
    expr_text(w, x, xs, sizeof xs);

    // The function's first parameter must be the same type.
    if (!type_same_named(pt, xt)) {
        snprintf(msg, sizeof msg, "%.*s's first parameter is not a %s.%.*s, "
                 "so it can't be used as %s", (int)nt->len, nt->start,
                 m->module, (int)type_name->len, type_name->start, use);
        error_w(w, err_tok, msg);
        return 0;
    }

    // Pointers: & or * to go from x to the parameter.
    int diff = type_depth(pt) - type_depth(xt);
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
        generic_inner_use(w->f, w->f->tree->kids[w->item], x->first, inner_owner,
                          inner_def, inner_types, inner_count,
                          before.data + strlen(cname));
        if (lead) generic_inner_lead(w->f, lead);
    } else {
        if (lead) {
            strbuf_t all = {0};
            strbuf_add_str(&all, lead);
            strbuf_add_str(&all, before.data);
            strbuf_free(&before);
            before = all;
        }
        wrap_token(w, x->first, before.data, "");
    }
    if (wrap) wrap_token(w, x->last, "", ")");
    strbuf_free(&before);
    return 1;
}
#line 1377 "src/types.c-l"
// The C name to call and its first parameter's type, for module function
// func (of module m) called on x: cl_module_m_set; for a generic one the
// version for the types worked out from x and the other arguments
// (cl_module_list_push__int). Returns 0 on error (after saying why).
static int call_target(walker_t *w, const cl_file_t *m, const node_t *func,
                       const node_t *gdef, const token_t *nt,
                       const node_t *const *args, size_t nargs, size_t err_tok,
                       strbuf_t *cname, const type_t **pt) {
    if (!gdef) {
        strbuf_add_str(cname, "cl_module_");
        strbuf_add_str(cname, m->c_module);
        strbuf_add_str(cname, "_");
        strbuf_add(cname, nt->start, nt->len);
        *pt = param_type(m, func, func->names[0]);
        return 1;
    }
    const type_t *types[MAX_TYPE_PARAMS];
    if (!work_out(w, m, gdef, args, nargs, 1, err_tok, types, 1, NULL)) return 0;
    if (w->in_generic) {
        // its version depends on the outer generic's T: start_call writes
        // it per version (its types are in terms of T)
        w->inner_def = gdef;
        w->inner_owner = m;
        w->inner_count = gdef->name_count < 16 ? gdef->name_count : 16;
        for (size_t k = 0; k < w->inner_count; k++) w->inner_types[k] = types[k];
        *pt = type_substitute(m, gdef, types, param_type(m, func, func->names[0]));
        return 1;
    }
    strbuf_add_str(cname, generic_version(w->f, m, gdef, types, w->item));
    *pt = type_substitute(m, gdef, types, param_type(m, func, func->names[0]));
    return 1;
}
#line 1410 "src/types.c-l"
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
#line 1434 "src/types.c-l"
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
#line 1478 "src/types.c-l"
static void tt_add(ttext_t *t, const char *s) {
    strbuf_add_str(&t->text, s);
}
#line 1482 "src/types.c-l"
static void tt_type(ttext_t *t, const type_t *type) {
    size_t k = 0;
    while (k < t->count && t->types[k] != type) k++;
    if (k == 26) {                       // (too many: written as it is now)
        ty_print(type, NULL, TY_EMIT, &t->text);
        return;
    }
    if (k == t->count) t->types[t->count++] = type;
    char mark[2] = {CL_TYPE_MARK, (char)('a' + k)};
    strbuf_add(&t->text, mark, 2);
}
#line 1494 "src/types.c-l"
// Puts `before` before token tok's text and `after` after it (each can
// be NULL): at once, or inside a generic for each version's copy.
static void wrap_typed(walker_t *w, size_t tok, const ttext_t *before,
                       const ttext_t *after) {
    const ttext_t *both[2] = {before, after};
    for (int i = 0; i < 2; i++) {
        const ttext_t *t = both[i];
        if (!t || !t->text.len) continue;
        if (w->in_generic && t->count) {
            generic_inner_text(w->f, w->f->tree->kids[w->item], tok, i == 1,
                               t->text.data, t->types, t->count);
            continue;
        }
        char *text = generic_text(t->text.data, t->types, t->count);
        wrap_token(w, tok, i == 0 ? text : "", i == 1 ? text : "");
        free(text);
    }
}
#line 1513 "src/types.c-l"
// The node inside n that starts at token tok and is written from its
// type tree (a type, or [int]max), or NULL.
static const node_t *typed_node_at(const node_t *n, size_t tok) {
    if (n->first == tok && (n->flags & NODE_CLIKE) &&
        (n->kind == NODE_TYPE || n->kind == NODE_INSTANCE)) {
        return n;
    }
    for (size_t i = 0; i < n->kid_count; i++) {
        const node_t *kid = n->kids[i];
        if (tok < kid->first || tok > kid->last) continue;
        const node_t *found = typed_node_at(kid, tok);
        if (found) return found;
    }
    return NULL;
}
#line 1529 "src/types.c-l"
// [int]max as a "type": the printer writes it as its version's name.
static const type_t *version_as_type(const cl_file_t *g, const node_t *n,
                                     const node_t *gdef,
                                     const type_t *const *types) {
    const cl_file_t *owner;
    const node_t *def = generic_lookup(g, n->name, 0, &owner);
    if (!def || def->name_count != n->kid_count) return NULL;
    type_t *t = ty_base(T_NAMED);
    t->kind = TY_GENERIC;
    t->def_file = owner;
    t->def_tok = generic_name_token(owner, def);
    t->arg_count = n->kid_count;
    t->args = calloc(n->kid_count ? n->kid_count : 1, sizeof *t->args);
    if (!t->args) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    for (size_t k = 0; k < n->kid_count; k++) {
        const node_t *kid = n->kids[k];
        t->args[k] = (type_t *)type_substitute(
            g, gdef, types, type_written(g, kid->first, kid->last + 1));
        if (!t->args[k]) return NULL;
    }
    return t;
}
#line 1555 "src/types.c-l"
// The C text of default value d (in file g) into out: its tokens with
// g's C names. Its types are written from their trees; in a generic's
// default (gdef), with its type names as `types`: (T)100 -> (int)100.
static void default_text(const cl_file_t *g, const node_t *d,
                         const node_t *gdef, const type_t *const *types,
                         ttext_t *out) {
    const token_t *toks = g->tokens.items;
    for (size_t t = d->first; t <= d->last; t++) {
        const node_t *typed = typed_node_at(d, t);
        const type_t *type = NULL;
        if (typed && typed->kind == NODE_TYPE) {
            type = type_substitute(g, gdef, types,
                                   type_written(g, typed->first, typed->last + 1));
        } else if (typed) {
            type = version_as_type(g, typed, gdef, types);
        }
        const char *r = g->replace ? g->replace[t] : NULL;
        if (!type && r && !*r) continue;
        if (t > d->first && toks[t].start > toks[t - 1].start + toks[t - 1].len) {
            tt_add(out, " ");
        }
        if (type) {
            tt_type(out, type);
            t = typed->last;
        } else if (r) {
            tt_add(out, r);
        } else {
            strbuf_add(&out->text, toks[t].start, toks[t].len);
        }
    }
}
#line 1587 "src/types.c-l"
// The missing arguments of a call with nargs arguments to the function
// (or declaration) d with default values, in file g: ", 2, 3" into out
// (nothing if none is missing). For a generic (gdef), gtypes are its
// types. err_tok: where to report. Returns 0 on error.
static int defaults_text(walker_t *w, const node_t *d, const cl_file_t *g,
                         const node_t *gdef, const type_t *const *gtypes,
                         size_t nargs, size_t err_tok, ttext_t *out) {
    if (nargs >= d->param_count) return 1;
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
            return 0;
        }
        if (k > 0) tt_add(out, ", ");
        default_text(g, d->defaults[k], gdef, gtypes, out);
    }
    return 1;
}
#line 1613 "src/types.c-l"
// f(1) with  int f(int a, int b = 2, int c = 3)  ->  f(1, 2, 3)
// (also [int]clamp(5) and clamp(5): T worked out from the arguments)
static void fill_defaults(walker_t *w, const node_t *call) {
    const node_t *callee = call->kids[0];
    const cl_file_t *g;
    const node_t *gdef = NULL, *d;
    const type_t *types[MAX_TYPE_PARAMS];
    if (generic_call(w, call, &g, &gdef, types, 0)) {
        d = gdef->kids[0];
    } else {
        gdef = NULL;
        d = call_defaults(w, callee, &g);
    }
    if (!d || !d->defaults) return;
    size_t name = callee->kind == NODE_INSTANCE ? callee->name : callee->first;
    ttext_t b = {0};
    if (defaults_text(w, d, g, gdef, types, call->kid_count - 1, name, &b)) {
        wrap_typed(w, call->last, &b, NULL);         // before the )
    }
    strbuf_free(&b.text);
}
#line 1640 "src/types.c-l"
// Does every return in n (and below) give back the first parameter itself
// (return l;)? *count: how many returns.
static int returns_param(const token_t *toks, const node_t *n, const token_t *p,
                         size_t *count) {
    if (n->kind == NODE_RETURN) {
        const node_t *v = n->kid_count == 1 ? n->kids[0] : NULL;
        while (v && v->kind == NODE_PAREN && v->kid_count == 1) v = v->kids[0];
        (*count)++;
        return v && v->kind == NODE_NAME && v->first == v->last &&
               toks[v->first].len == p->len &&
               memcmp(toks[v->first].start, p->start, p->len) == 0;
    }
    for (size_t i = 0; i < n->kid_count; i++) {
        if (!returns_param(toks, n->kids[i], p, count)) return 0;
    }
    return 1;
}
#line 1658 "src/types.c-l"
// Module function func (of file g) gives back its first parameter: every
// return is  return l;  (l that parameter). Then x.f(...); as a statement
// writes the result back: x = f(x, ...);
static int returns_first_param(const cl_file_t *g, const node_t *func) {
    if (func->kind != NODE_FUNC || func->name_count == 0 || func->kid_count == 0) {
        return 0;                                // (a prototype: no body)
    }
    size_t count = 0;
    const token_t *toks = g->tokens.items;
    return returns_param(toks, func->kids[0], &toks[func->names[0]], &count) && count > 0;
}
#line 1670 "src/types.c-l"
static void receiver_call(walker_t *w, const node_t *call) {
    const node_t *callee = call->kids[0];
    const type_t *xt;
    const node_t *gdef;
    const cl_file_t *fo;                       // the file with the function
    const node_t *func = method_of(w, callee, &xt, &gdef, &fo);
    if (!func) return;                         // plain C

    const node_t *x = callee->kids[0];
    const cl_file_t *m = type_under(xt)->def_file;
    size_t name = callee->name;
    const token_t *nt = &w->toks[name];
    const token_t *type_name = &m->tokens.items[type_under(xt)->def_tok];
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
    if (type_has_field(type_under(xt), nt)) {
        snprintf(msg, sizeof msg, "%s.%.*s is both a field of %s.%.*s and a "
                 "function in module %s; rename one", xs, (int)nt->len,
                 nt->start, m->module, (int)type_name->len, type_name->start,
                 m->module);
        error_w(w, name, msg);
        return;
    }
    if (arrow && type_depth(xt) == 0) {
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
    const type_t *pt;
    int ok = call_target(w, fo, func, gdef, nt, args, nargs, name, &cname, &pt);
    // l.push(5); with push(List l, ...) { ... return l; }: l = push(l, 5);
    strbuf_t lead = {0};
    if (ok && (call->flags & NODE_STATEMENT) && type_depth(pt) == 0 &&
        returns_first_param(fo, func)) {
        for (int d = type_depth(xt); d > 0; d--) strbuf_add_str(&lead, "*");
        if (type_depth(xt) > 0) strbuf_add_str(&lead, "(");
        range_c_text(w, x->first, x->last, &lead);
        if (type_depth(xt) > 0) strbuf_add_str(&lead, ")");
        strbuf_add_str(&lead, " = ");
    }
    ok = ok && start_call(w, m, cname.data, pt, nt, x, xt, name, use, lead.data);
    strbuf_free(&lead);
    strbuf_free(&cname);
    if (!ok) return;

    set_token(w, callee->op, "");                         // .
    set_token(w, name, "");                               // set
    set_token(w, callee->last + 1, call->kid_count > 1 ? ", " : "");   // (

    // an array or a string where a parameter is a slice: l.append(a)
    {
        const type_t *st[MAX_TYPE_PARAMS];
        if (!gdef || work_out(w, fo, gdef, args, nargs, 1, name, st, 0, NULL)) {
            for (size_t j = 1; j < call->kid_count; j++) {
                const type_t *p = param_at(fo, func->name, j);
                if (gdef && p) p = type_substitute(fo, gdef, st, p);
                if (p) slice_from(w, call->kids[j], p, 0);
            }
        }
    }

    // default values: v.reserve() with reserve(t *v, size_t n = 8)
    const cl_file_t *dg = fo;
    const node_t *d = gdef ? gdef->kids[0] : defaults_in(m, nt, &dg);
    const type_t *types[MAX_TYPE_PARAMS];
    if (!d || !d->defaults) return;
    if (gdef && !work_out(w, fo, gdef, args, nargs, 1, name, types, 0, NULL)) return;
    ttext_t b = {0};
    if (defaults_text(w, d, dg, gdef, types, nargs, name, &b)) {
        wrap_typed(w, call->last, &b, NULL);             // before the )
    }
    strbuf_free(&b.text);
}
#line 1770 "src/types.c-l"
// a $set b  ->  cl_module_m_set(a, b)      $lsb a  ->  cl_module_m_lsb(a)
// m is the module of a's type. Unlike x.name(), there is no plain C
// meaning to fall back to, so anything that doesn't fit is an error.
static void operator_call(walker_t *w, const node_t *n) {
    int binary = n->kind == NODE_BINARY;
    const token_t *op = &w->toks[n->op];
    token_t fn = op_name(op);
    const node_t *x = n->kids[0];
    const type_t *xt = expr_type(w, x);
    char xs[64];
    char use[160];
    char msg[400];
    expr_text(w, x, xs, sizeof xs);
    if (binary) {
        snprintf(use, sizeof use, "%s %.*s ...", xs, (int)op->len, op->start);
    } else {
        snprintf(use, sizeof use, "%.*s %s", (int)op->len, op->start, xs);
    }

    if (!type_is_module_type(xt)) {
        if (type_unknown(xt)) {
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
    const cl_file_t *m = type_under(xt)->def_file;
    const node_t *gdef;
    const cl_file_t *fo;                       // the file with the function
    const node_t *func = module_function(&xt, &fn, &gdef, &fo);
    if (func) m = type_under(xt)->def_file;         // (a typedef's type's module)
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
    const type_t *pt;
    int ok = call_target(w, fo, func, gdef, &fn, (const node_t *const *)n->kids,
                         n->kid_count, n->op, &cname, &pt) &&
             start_call(w, m, cname.data, pt, &fn, x, xt, n->op, use, NULL);
    strbuf_free(&cname);
    if (!ok) return;
    ttext_t end = {0};                      // the default values, then )
    if (d) {
        const type_t *types[MAX_TYPE_PARAMS];
        if (gdef && !work_out(w, fo, gdef, (const node_t *const *)n->kids,
                              n->kid_count, 1, n->op, types, 0, NULL)) {
            return;
        }
        if (!defaults_text(w, d, dg, gdef, types, need, n->op, &end)) {
            strbuf_free(&end.text);
            return;
        }
    }
    tt_add(&end, ")");
    if (binary) {
        set_token(w, n->op, ",");                         // $set -> ,
        wrap_typed(w, n->kids[1]->last, NULL, &end);
    } else {
        set_token(w, n->op, "");                          // $lsb (now before a)
        wrap_typed(w, x->last, NULL, &end);
    }
    strbuf_free(&end.text);
}
#line 1876 "src/types.c-l"
// p.x  ->  p->x  when p is a pointer: "." goes through one pointer.
static void dot_on_pointer(walker_t *w, const node_t *n) {
    if (!is_punct(&w->toks[n->op], ".")) return;
    const node_t *x = n->kids[0];
    // bitset.x is a module name, not a field
    if (x->kind == NODE_NAME && memchr(w->toks[x->first].start, '.',
                                       w->toks[x->first].len)) {
        return;
    }
    int d = type_depth(expr_type(w, x));
    if (d == 1) {
        set_token(w, n->op, "->");
    } else if (d > 1) {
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
#line 1900 "src/types.c-l"
// max(a, b)  ->  max__int(a, b): T worked out from the arguments.
static void generic_call_rewrite(walker_t *w, const node_t *n) {
    const node_t *callee = n->kids[0];
    if (callee->kind != NODE_NAME || find_var(w, &w->toks[callee->first])) return;
    const cl_file_t *owner;
    const node_t *def = generic_lookup(w->f, callee->first, 0, &owner);
    if (!def) return;
    const type_t *types[MAX_TYPE_PARAMS];
    if (!generic_call(w, n, &owner, &def, types, 1)) return;

    if (w->in_generic) {
        // max(a, b) inside a generic: made per version (generic_expand)
        generic_inner_use(w->f, w->f->tree->kids[w->item], callee->first, owner,
                          def, types, def->name_count, NULL);
    } else {
        const char *cname = generic_version(w->f, owner, def, types, w->item);
        set_token(w, callee->first, cname);
    }
}
#line 1920 "src/types.c-l"
// ------------------------------------------------------------------
// Slices: s[i], a[lo..hi], an array or a string where a slice is wanted
// ------------------------------------------------------------------

// ", __FILE__, __LINE__" with -checks (where it went wrong), else "".
static const char *check_args(void) {
    return cl_checks ? ", __FILE__, __LINE__" : "";
}
#line 1929 "src/types.c-l"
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
#line 1941 "src/types.c-l"
// Token tok becomes  NAME( + its text, NAME the version of slice helper
// `helper` (slice_of, slice_part, slice_at) for element type elem (in a
// generic: per version).
static void slice_helper_at(walker_t *w, const char *helper, const type_t *elem,
                            size_t tok) {
    const node_t *def = slice_generic(helper);
    const type_t *types[1] = {elem};
    if (w->in_generic) {
        generic_inner_use(w->f, w->f->tree->kids[w->item], tok, cl_slices, def,
                          types, 1, "(");
        return;
    }
    strbuf_t before = {0};
    strbuf_add_str(&before, generic_version(w->f, cl_slices, def, types, w->item));
    strbuf_add_str(&before, "(");
    wrap_token(w, tok, before.data, "");
    strbuf_free(&before);
}
#line 1960 "src/types.c-l"
// s[i] with s a slice: s.ptr[i], with -checks slice_at__int(s, i, ...)[0].
static void slice_index_rewrite(walker_t *w, const node_t *n) {
    const node_t *base = n->kids[0];
    const type_t *bt = expr_type(w, base);
    if (!type_is_slice(bt)) return;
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
    slice_helper_at(w, "slice_at", type_slice_elem(bt), base->first);
}
#line 1979 "src/types.c-l"
// a[lo..hi]: slice_of__int(a, sizeof(a) / sizeof(a)[0], lo, hi) for an
// array (SIZE_MAX as the size of a pointer's, and for a left out hi);
// s[lo..hi] of a slice: slice_part__int(s, lo, hi).
static void slice_rewrite(walker_t *w, const node_t *n) {
    const node_t *base = n->kids[0];
    const node_t *hi = NULL;
    int has_lo = !is_punct(&w->toks[n->name + 1], "..");
    if (n->kid_count > 1 + (size_t)has_lo) hi = n->kids[1 + has_lo];
    const type_t *bt = expr_type(w, base);
    char xs[64], msg[256];
    expr_text(w, base, xs, sizeof xs);

    const char *helper;
    const type_t *elem;
    strbuf_t open = {0};
    strbuf_add_str(&open, ", ");
    if (type_is_slice(bt)) {
        helper = "slice_part";
        elem = type_slice_elem(bt);
    } else if (type_pointee(bt) && !type_unknown(bt)) {
        helper = "slice_of";
        elem = type_pointee(bt);
        if (type_is_array(bt)) {                                  // int a[3]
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
        if (type_unknown(bt)) {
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
#line 2050 "src/types.c-l"
// arg is an array or a string where slice type st is wanted: written as
// slice_of__int(a, sizeof(a) / sizeof(a)[0], 0, SIZE_MAX), or with brace
// (an initializer, also of a global) as { a, sizeof(a) / sizeof(a)[0] }.
// "abc" has length 3 (sizeof("abc") - 1).
static void slice_from(walker_t *w, const node_t *arg, const type_t *st, int brace) {
    if (!type_is_slice(st)) return;
    const type_t *at = expr_type(w, arg);
    // char[..] where const char[..] is wanted: slice_const__char(s) (the
    // other way, const to not const, is left to C: an error there)
    const type_t *want = type_slice_elem(st), *have = type_slice_elem(at);
    if (have && want && (want->quals & TQ_CONST) && !(have->quals & TQ_CONST) &&
        type_same_c(type_without_const(want), have)) {
        wrap_token(w, arg->last, "", ")");
        slice_helper_at(w, "slice_const", have, arg->first);
        return;
    }
    if (!type_is_array(at)) return;
    // (int m[2][3] is a slice of arrays, not of int: left to C)
    if (type_is_array(type_pointee(at)) && !type_is_array(type_slice_elem(st))) return;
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
        slice_helper_at(w, "slice_of", type_slice_elem(st), arg->first);   // generic it
    }                                                       // takes the token's text)
    strbuf_free(&tail);
}
#line 2095 "src/types.c-l"
// int a[..] = {1, 5, 9}: a hidden array and its slice,
// { (int[]){1, 5, 9}, 3 } (for globals too: the array is static there).
// Items for a slice of slices or of strings become slices the same way.
static void slice_from_list(walker_t *w, const node_t *list, const type_t *st) {
    const type_t *elem = type_slice_elem(st);
    if (type_is_slice(elem)) {                           // {{1, 2}, {3}}, {"ab", "c"}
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
    // (elem[]){ ... }: its type
    ttext_t open = {0}, close = {0};
    const type_t *array = ty_array(elem);
    // how many: counted, unless [3] = x or # lines can change it
    int counted = 1;
    for (size_t k = 0; k < list->kid_count; k++) {
        if (list->kids[k]->kind == NODE_DESIGNATED) counted = 0;
    }
    for (size_t i = list->first; i <= list->last; i++) {
        if (w->toks[i].kind == TOK_DIRECTIVE) counted = 0;
    }
    tt_add(&open, "{ (");
    tt_type(&open, array);
    tt_add(&open, ")");
    char count[32];
    if (counted) {
        snprintf(count, sizeof count, "%zu", list->kid_count);
        tt_add(&close, ", ");
        tt_add(&close, count);
        tt_add(&close, " }");
    } else {
        strbuf_t items = {0};
        range_c_text(w, list->first, list->last, &items);
        tt_add(&close, ", sizeof((");
        tt_type(&close, array);
        tt_add(&close, ")");
        tt_add(&close, items.data);
        tt_add(&close, ") / sizeof((");
        tt_type(&close, array);
        tt_add(&close, ")");
        tt_add(&close, items.data);
        tt_add(&close, ")[0] }");
        strbuf_free(&items);
    }
    wrap_typed(w, list->last, NULL, &close);
    wrap_typed(w, list->first, &open, NULL);
    strbuf_free(&open.text);
    strbuf_free(&close.text);
}
#line 2151 "src/types.c-l"
// The type of parameter j of the function named by token `name` of g
// (int[..] s; also without a name: int[..]).
static const type_t *param_at(const cl_file_t *g, size_t name, size_t j) {
    const token_t *toks = g->tokens.items;
    size_t open = name + 1;
    if (!is_punct(&toks[open], "(")) return NULL;
    size_t close = match(toks, open), part = open + 1, k = 0;
    for (size_t i = open + 1; i <= close; i++) {
        if (i < close && is_open(&toks[i])) {
            i = match(toks, i);
            continue;
        }
        if (i != close && !is_punct(&toks[i], ",")) continue;
        if (k++ == j) return type_read_param(g, part, i);
        part = i + 1;
    }
    return NULL;
}
#line 2170 "src/types.c-l"
// f(a) with a slice parameter: an array or string argument becomes one.
static void slice_args(walker_t *w, const node_t *n) {
    const node_t *callee = n->kids[0];
    const node_t *def;
    const cl_file_t *owner;
    const type_t *types[MAX_TYPE_PARAMS];
    if (generic_call(w, n, &owner, &def, types, 0)) {          // sum(a)
        const node_t *func = def->kids[0];
        for (size_t j = 1; j < n->kid_count; j++) {
            const type_t *p = param_at(owner, func->name, j - 1);
            slice_from(w, n->kids[j], type_substitute(owner, def, types, p), 0);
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
#line 2198 "src/types.c-l"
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
        const type_t *t = type_of_name(w->f, n->first, n->last + 1, name);
        const type_t *rt = type_real(t);
        if (v->kind == NODE_INIT_LIST && type_is_slice(t)) {
            slice_from_list(w, v, t);
        } else if (v->kind == NODE_INIT_LIST && rt && rt->kind == TY_ARRAY &&
                   type_is_slice(rt->elem)) {
            // str.Str a[] = {"b", "ab"}: each item a slice
            for (size_t i = 0; i < v->kid_count; i++) {
                const node_t *item = v->kids[i];
                if (item->kind == NODE_DESIGNATED) item = item->kids[0];
                if (item->kind == NODE_INIT_LIST) slice_from_list(w, item, rt->elem);
                else slice_from(w, item, rt->elem, 1);
            }
        } else {
            slice_from(w, v, t, 1);
        }
    }
}
#line 2229 "src/types.c-l"
// +=, -=, <<=, ... (not = or ==, !=, <=, >=)
static int is_compound_assign(const token_t *op) {
    static const char *const ops[] = {
        "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=", "<<<=", ">>>=",
    };
    for (size_t i = 0; i < sizeof ops / sizeof ops[0]; i++) {
        if (op->kind == TOK_PUNCT && tok_is(op, ops[i])) return 1;
    }
    return 0;
}
#line 2240 "src/types.c-l"
// Might a field of type t take no room (heap *alloc, see emit.c)? Known
// now, or (inside a generic, t is T or T *) decided per version.
static int may_take_no_room(walker_t *w, const type_t *t) {
    if (!t) return 0;
    if (type_takes_no_room(t)) return 1;
    if (!w->in_generic) return 0;
    const node_t *def = w->f->tree->kids[w->item];
    const type_t *r = t->kind == TY_POINTER ? t->elem : t;
    return type_param_index(w->f, def, r) >= 0;
}
#line 2251 "src/types.c-l"
// x.f with f a field that may take no room: marked (emit.c writes NULL).
static void room_member(walker_t *w, node_t *n) {
    const type_t *ft = expr_type(w, n);
    if (!may_take_no_room(w, ft)) return;
    n->room = ft;
    n->room_kind = ROOM_READ;
}
#line 2259 "src/types.c-l"
// A { } list for type st (a struct, or an array of structs): marked if
// one of its fields may take no room (emit.c leaves that field's item
// out); the lists inside it too (a struct in it, an array's items).
static void room_list(walker_t *w, node_t *list, const type_t *st) {
    while (list && list->kind == NODE_PAREN && list->kid_count == 1) list = list->kids[0];
    if (!list || list->kind != NODE_INIT_LIST || !st) return;
    const type_t *r = type_real(st);
    if (!r || r->kind == TY_POINTER) return;
    if (r->kind == TY_ARRAY) {                       // { {...}, {...} }
        for (size_t i = 0; i < list->kid_count; i++) {
            node_t *item = list->kids[i];
            if (item->kind == NODE_DESIGNATED) item = item->kids[0];
            room_list(w, item, r->elem);
        }
        return;
    }
    const cl_file_t *g;
    size_t open, close;
    if (!type_struct_body(r, &g, &open, &close)) return;
    size_t names[256];
    const type_t *types[256];
    size_t count = 0, pos = open + 1, ff, fe;
    while (count < 256 && ty_next_field(g, &pos, &ff, &fe)) {
        ty_decl_t d;
        if (!type_read_decl(g, ff, fe, &d)) return;
        for (size_t k = 0; k < d.count && count < 256; k++) {
            if (d.names[k].name == NO_TOKEN) continue;
            const type_t *ft = type_field(r, &g->tokens.items[d.names[k].name]);
            names[count] = d.names[k].name;
            types[count++] = ft;
            if (may_take_no_room(w, ft)) {
                list->room = st;
                list->room_kind = ROOM_LIST;
            }
        }
        ty_decl_free(&d);
    }
    // the lists in it: the same order as emit.c counts
    size_t at = 0;
    for (size_t i = 0; i < list->kid_count; i++) {
        node_t *item = list->kids[i];
        if (item->kind == NODE_DESIGNATED) {
            const token_t *d0 = &w->toks[item->first];
            if (!is_punct(d0, ".") || w->toks[item->first + 1].kind != TOK_NAME) return;
            size_t k;
            for (k = 0; k < count; k++) {
                if (same_text(&g->tokens.items[names[k]], &w->toks[item->first + 1])) break;
            }
            at = k;
            item = item->kids[0];
        }
        if (at < count) room_list(w, item, types[at]);
        at++;
    }
}
#line 2315 "src/types.c-l"
// int x = f(), y = g();  each value's call gets its name's type.
static void want_decl_values(walker_t *w, const node_t *n) {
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
        const type_t *t = type_of_name(w->f, n->first, n->last + 1, name);
        want(w, v, t);
        room_list(w, (node_t *)v, t);                // struct box b = { ... }
    }
}
#line 2333 "src/types.c-l"
// f(g()): each argument's call gets its parameter's type (f a plain or
// module function; for a generic f the types are not known yet).
static void want_args(walker_t *w, const node_t *n) {
    const node_t *callee = n->kids[0];
    if (callee->kind != NODE_NAME || find_var(w, &w->toks[callee->first])) return;
    const cl_file_t *m;
    const node_t *item;
    size_t name;
    if (generic_lookup(w->f, callee->first, 0, &m)) return;
    if (!module_item(w->f, callee->first, &m, &item, &name) &&
        !plain_item(w->f, callee->first, &m, &item, &name)) {
        return;
    }
    if (item->kind != NODE_FUNC && item->kind != NODE_DECL) return;
    for (size_t j = 1; j < n->kid_count; j++) want(w, n->kids[j], param_at(m, name, j - 1));
}
#line 2352 "src/types.c-l"
// Expressions whose type -types prints (not type names or { } lists).
static int is_value(const node_t *n) {
    return n->kind >= NODE_NAME && n->kind != NODE_TYPE &&
           n->kind != NODE_INIT_LIST && n->kind != NODE_DESIGNATED &&
           n->kind != NODE_GENERIC_CASE;
}
#line 2359 "src/types.c-l"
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
#line 2371 "src/types.c-l"
static void visit(walker_t *w, const node_t *n) {
    int value = w->print && is_value(n);
    if (value) {
        print_type(w, n);
        w->indent++;
    }
    visit_node(w, n);
    if (value) w->indent--;
}
#line 2381 "src/types.c-l"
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
        {
            ty_decl_t d;
            if (type_read_decl(w->f, n->first, n->last + 1, &d)) {
                for (size_t i = 0; i < d.count; i++) {
                    const type_t *t = d.names[i].type;
                    if (d.names[i].name == NO_TOKEN || t->kind == TY_FUNC) continue;
                    add_var(w, d.names[i].name, t);
                }
                ty_decl_free(&d);
            } else {                         // (a macro clc can't read)
                for (size_t i = 0; i < n->name_count; i++) {
                    add_var(w, n->names[i], NULL);
                }
            }
        }
        want_decl_values(w, n);
        for (size_t i = 0; i < n->kid_count; i++) visit(w, n->kids[i]);
        if (!w->print) slice_decl_values(w, n);
        return;                  // the names stay for the rest of the block
    case NODE_CALL: {
        // inner parts first: in b.with(1).count() the outer rewrite goes
        // around what the inner one wrote
        const type_t *xt;
        const node_t *gdef;
        const node_t *callee = n->kids[0];
        const cl_file_t *fo;
        if (w->in_generic && callee->kind == NODE_MEMBER) {
            // x.name(...) with x a T (or T *): per version (generics.c)
            const type_t *x0 = expr_type(w, callee->kids[0]);
            const type_t *u = x0 ? type_under(x0) : NULL;
            if (u && u->kind == TY_PARAM) {
                visit(w, callee->kids[0]);
                for (size_t i = 1; i < n->kid_count; i++) visit(w, n->kids[i]);
                if (!w->print) {
                    generic_inner_recv(w->f, w->f->tree->kids[w->item], n, x0);
                }
                return;
            }
        }
        if (method_of(w, callee, &xt, &gdef, &fo)) {
            // x.name(...) is a method call: its "." is not a field access
            // (the receiver rewrite handles pointers), so skip the member
            visit(w, callee->kids[0]);
            for (size_t i = 1; i < n->kid_count; i++) visit(w, n->kids[i]);
            if (!w->print) receiver_call(w, n);
        } else {
            want_args(w, n);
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
            w->want_count = 0;
            visit(w, n->kids[i]);
        }
        return;
    case NODE_MEMBER:
        visit(w, n->kids[0]);
        if (!w->print) dot_on_pointer(w, n);
        room_member(w, (node_t *)n);                 // h.alloc: maybe no room
        return;
    case NODE_COMPOUND:                              // (struct box){ ... }
        for (size_t i = 0; i < n->kid_count; i++) visit(w, n->kids[i]);
        if (n->kid_count == 2) {
            room_list(w, n->kids[1], type_written(w->f, n->kids[0]->first,
                                                  n->kids[0]->last + 1));
        }
        return;
    case NODE_BINARY:
    case NODE_UNARY:
        if (n->kind == NODE_BINARY && is_punct(&w->toks[n->op], "=")) {
            want(w, n->kids[1], expr_type(w, n->kids[0]));        // x = f()
        }
        for (size_t i = 0; i < n->kid_count; i++) visit(w, n->kids[i]);
        if (!w->print && w->toks[n->op].kind == TOK_OPNAME) operator_call(w, n);
        if (!w->print && n->kind == NODE_BINARY && is_punct(&w->toks[n->op], "=")) {
            slice_from(w, n->kids[1], expr_type(w, n->kids[0]), 0);   // s = a;
        }
        if (n->kind == NODE_BINARY && n->kids[0]->room_kind == ROOM_READ) {
            if (is_punct(&w->toks[n->op], "=")) {    // h.alloc = x: dropped
                ((node_t *)n)->room = n->kids[0]->room;
                ((node_t *)n)->room_kind = ROOM_WRITE;
            } else if (is_compound_assign(&w->toks[n->op]) &&
                       type_takes_no_room(n->kids[0]->room)) {
                error_w(w, n->op, "this field takes no room (a pointer to a "
                        "struct with no fields is left out of its struct): "
                        "only = can change it (it does nothing)");
            }
        }
        if (n->kind == NODE_UNARY && is_punct(&w->toks[n->op], "&") &&
            n->kids[0]->room_kind == ROOM_READ && type_takes_no_room(n->kids[0]->room)) {
            error_w(w, n->op, "this field takes no room (a pointer to a struct "
                    "with no fields is left out of its struct): it has no address");
        }
        return;
    case NODE_RETURN: {
        const node_t *func = w->f->tree->kids[w->item];
        if (func->kind == NODE_GENERIC_DEF) func = func->kids[0];
        if (n->kid_count == 1 && func->kind == NODE_FUNC) {      // return f()
            want(w, n->kids[0], item_type(w->f, func, func->name, 1));
            room_list(w, n->kids[0], item_type(w->f, func, func->name, 1));
        }
        for (size_t i = 0; i < n->kid_count; i++) visit(w, n->kids[i]);
        // return a;  in a function that returns a slice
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
#line 2524 "src/types.c-l"
void print_types(cl_file_t *f) {
    walker_t w = {f, f->tokens.items, NULL, 0, 0, 0, 1, 0, 0, 0, NULL, NULL,
                  {NULL}, 0, NULL, NULL, 0, 0};
    visit(&w, f->tree);
    free(w.vars);
    free(w.want_node);
    free(w.want_type);
}
#line 2533 "src/types.c-l"
int type_rewrites(cl_file_t *f) {
    walker_t w = {f, f->tokens.items, NULL, 0, 0, 0, 0, 0, 0, 0, NULL, NULL,
                  {NULL}, 0, NULL, NULL, 0, 0};
    visit(&w, f->tree);
    free(w.vars);
    free(w.want_node);
    free(w.want_type);
    return !w.failed;
}
