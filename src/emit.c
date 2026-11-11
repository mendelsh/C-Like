// Writing the C output: copying tokens, and <<< >>> (rotate).
// defer is in defer.c.

#include "emit_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Written at the top of the C output when the file uses <<< or >>>.
// Every name here that starts with cl_ / CL_ gets the number from
// names.h added when it is written (cl_rotl -> cl_<number>_rotl), see
// add_with_prefix(). The #ifndef keeps it from being defined twice if
// two generated files end up in one .c file.
//
// CL_ROT_ is the rotate itself: shift one way, shift the rest the other
// way, OR them. "& (bits - 1)" keeps the count in range, so rotating by
// 0, by the full width, or by -1 is fine. gcc and clang turn this into a
// single rotate instruction.
//
// Signed types (and plain char) rotate their bits as the unsigned type
// of the same size, and the result goes back to the signed type:
// with 32-bit int, 1 <<< 31 is INT_MIN and -1 <<< 1 is -1. Like C's
// shifts, the value is not promoted first: a uint8_t rotates in 8 bits.
//
// CL_UNUSED_: clang warns about helper functions a file doesn't use.
//
// cl_rotl(x, n) picks the helper function for x's type with _Generic, so
// x is evaluated only once (x++ <<< 1 is fine). Only integer types are
// allowed; anything else (float, pointer, ...) picks
// cl_rotate_needs_an_integer_type, which gives a compile error with that
// name in it.
//
// cl_rotl_const(x, n) is the same as a plain expression, for places where
// C needs a constant (a function call is never a constant in C). x and n
// are used more than once there, which is fine: C does not allow x++,
// calls or = in a constant anyway.
static const char *rotate_helpers =
    "/* ---- c-like: helpers for <<< and >>> (rotate) ---- */\n"
    "#ifndef CL_ROTATE_HELPERS\n"
    "#define CL_ROTATE_HELPERS\n"
    "#include <limits.h>\n"
    "#define CL_ROT_(T, x, n, A, B) ((T)(((T)(x) A ((n) & (sizeof(T) * CHAR_BIT - 1))) | ((T)(x) B ((0u - (n)) & (sizeof(T) * CHAR_BIT - 1)))))\n"
    "#if defined(__GNUC__) || defined(__clang__)\n"
    "#define CL_UNUSED_ __attribute__((unused))\n"
    "#else\n"
    "#define CL_UNUSED_\n"
    "#endif\n"
    "#define CL_ROT_FUNCS_(T, s) \\\n"
    "    static inline CL_UNUSED_ T cl_rotl_##s(T x, unsigned n) { return CL_ROT_(T, x, n, <<, >>); } \\\n"
    "    static inline CL_UNUSED_ T cl_rotr_##s(T x, unsigned n) { return CL_ROT_(T, x, n, >>, <<); } \\\n"
    "    static inline CL_UNUSED_ T cl_rotl_set_##s(T *p, unsigned n) { return *p = cl_rotl_##s(*p, n); } \\\n"
    "    static inline CL_UNUSED_ T cl_rotr_set_##s(T *p, unsigned n) { return *p = cl_rotr_##s(*p, n); }\n"
    "#define CL_ROT_SIGNED_FUNCS_(T, UT, s, us) \\\n"
    "    static inline CL_UNUSED_ T cl_rotl_##s(T x, unsigned n) { return (T)cl_rotl_##us((UT)x, n); } \\\n"
    "    static inline CL_UNUSED_ T cl_rotr_##s(T x, unsigned n) { return (T)cl_rotr_##us((UT)x, n); } \\\n"
    "    static inline CL_UNUSED_ T cl_rotl_set_##s(T *p, unsigned n) { return *p = cl_rotl_##s(*p, n); } \\\n"
    "    static inline CL_UNUSED_ T cl_rotr_set_##s(T *p, unsigned n) { return *p = cl_rotr_##s(*p, n); }\n"
    "CL_ROT_FUNCS_(unsigned char, uc)\n"
    "CL_ROT_FUNCS_(unsigned short, us)\n"
    "CL_ROT_FUNCS_(unsigned int, u)\n"
    "CL_ROT_FUNCS_(unsigned long, ul)\n"
    "CL_ROT_FUNCS_(unsigned long long, ull)\n"
    "CL_ROT_SIGNED_FUNCS_(char, unsigned char, c, uc)\n"
    "CL_ROT_SIGNED_FUNCS_(signed char, unsigned char, sc, uc)\n"
    "CL_ROT_SIGNED_FUNCS_(short, unsigned short, s, us)\n"
    "CL_ROT_SIGNED_FUNCS_(int, unsigned int, i, u)\n"
    "CL_ROT_SIGNED_FUNCS_(long, unsigned long, l, ul)\n"
    "CL_ROT_SIGNED_FUNCS_(long long, unsigned long long, ll, ull)\n"
    "void cl_rotate_needs_an_integer_type(void);\n"
    "#define CL_ROT_PICK_(x, f) _Generic((x), unsigned char: f##_uc, unsigned short: f##_us, unsigned int: f##_u, unsigned long: f##_ul, unsigned long long: f##_ull, char: f##_c, signed char: f##_sc, short: f##_s, int: f##_i, long: f##_l, long long: f##_ll, default: cl_rotate_needs_an_integer_type)\n"
    "#define cl_rotl(x, n) CL_ROT_PICK_(x, cl_rotl)((x), (n))\n"
    "#define cl_rotr(x, n) CL_ROT_PICK_(x, cl_rotr)((x), (n))\n"
    "#define cl_rotl_set(p, n) CL_ROT_PICK_(*(p), cl_rotl_set)((p), (n))\n"
    "#define cl_rotr_set(p, n) CL_ROT_PICK_(*(p), cl_rotr_set)((p), (n))\n"
    "#define CL_ROT_AS_(T, UT, x, n, A, B) ((T)CL_ROT_(UT, x, n, A, B))\n"
    "#define CL_ROT_CONST_(x, n, A, B) _Generic((x), "
    "unsigned char: CL_ROT_(unsigned char, x, n, A, B), "
    "unsigned short: CL_ROT_(unsigned short, x, n, A, B), "
    "unsigned int: CL_ROT_(unsigned int, x, n, A, B), "
    "unsigned long: CL_ROT_(unsigned long, x, n, A, B), "
    "unsigned long long: CL_ROT_(unsigned long long, x, n, A, B), "
    "char: CL_ROT_AS_(char, unsigned char, x, n, A, B), "
    "signed char: CL_ROT_AS_(signed char, unsigned char, x, n, A, B), "
    "short: CL_ROT_AS_(short, unsigned short, x, n, A, B), "
    "int: CL_ROT_AS_(int, unsigned int, x, n, A, B), "
    "long: CL_ROT_AS_(long, unsigned long, x, n, A, B), "
    "long long: CL_ROT_AS_(long long, unsigned long long, x, n, A, B), "
    "default: cl_rotate_needs_an_integer_type)\n"
    "#define cl_rotl_const(x, n) CL_ROT_CONST_(x, n, <<, >>)\n"
    "#define cl_rotr_const(x, n) CL_ROT_CONST_(x, n, >>, <<)\n"
    "#endif\n"
    "/* ---- end of c-like helpers ---- */\n";

// ------------------------------------------------------------------
// Step 1: mark the nodes
// ------------------------------------------------------------------

static int is_rotate(const node_t *n, const token_t *toks) {
    if (n->kind != NODE_BINARY) return 0;
    const token_t *op = &toks[n->op];
    return tok_is(op, "<<<") || tok_is(op, ">>>") ||
           tok_is(op, "<<<=") || tok_is(op, ">>>=");
}

// Is this declaration static (or thread_local / constexpr)? Then its
// values must be constants, even inside a function.
static int decl_needs_const(const node_t *decl, const token_t *toks) {
    size_t end = decl->kid_count ? decl->kids[0]->first : decl->last;
    for (size_t i = decl->first; i < end; i++) {
        const token_t *t = &toks[i];
        if (t->kind == TOK_NAME &&
            (tok_is(t, "static") || tok_is(t, "_Thread_local") ||
             tok_is(t, "thread_local") || tok_is(t, "constexpr"))) {
            return 1;
        }
    }
    return 0;
}

// Sets HAS_ROTATE, HAS_DEFER and NEEDS_CONST on n and everything inside
// it. Returns the HAS_ROTATE / HAS_DEFER flags found in n.
static unsigned mark(node_t *n, const token_t *toks, int needs_const) {
    if (needs_const) n->flags |= NEEDS_CONST;
    unsigned found = 0;
    if (is_rotate(n, toks)) found |= HAS_ROTATE;
    if (n->kind == NODE_DEFER) found |= HAS_DEFER;
    if (n->kind == NODE_IMPORT || n->kind == NODE_MODULE) found |= HAS_IMPORT;
    if (n->kind == NODE_RETURN && n->kid_count &&
        n->kids[0]->kind == NODE_INIT_LIST) {
        found |= HAS_RETURN_LIST;
    }

    for (size_t i = 0; i < n->kid_count; i++) {
        node_t *kid = n->kids[i];
        int kid_const = needs_const;

        if (n->kind == NODE_FILE) kid_const = kid->kind == NODE_DECL;
        if (n->kind == NODE_CASE) kid_const = 1;
        if (n->kind == NODE_DECL && decl_needs_const(n, toks)) kid_const = 1;

        found |= mark(kid, toks, kid_const);
    }

    n->flags |= found;
    return found;
}

// ------------------------------------------------------------------
// Step 2: write the output
// ------------------------------------------------------------------

void emit_error(emitter_t *e, size_t i, const char *msg) {
    if (e->failed) return;
    const token_t *t = &e->toks[i];
    fprintf(stderr, "%s:%u:%u: error: %s\n", e->path, t->line, t->col, msg);
    e->failed = 1;
}

void add_internal(emitter_t *e, const char *rest) {
    strbuf_add_str(e->out, CL_PREFIX);
    strbuf_add_str(e->out, rest);
}

static int is_name_char(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_';
}

// Writes text, with every name that starts with cl_ or CL_ getting the
// number from names.h: cl_rotl -> cl_<number>_rotl.
static void add_with_prefix(strbuf_t *out, const char *text) {
    for (const char *c = text; *c; c++) {
        int name_start = c == text || !is_name_char(c[-1]);
        if (name_start && strncmp(c, "cl_", 3) == 0) {
            strbuf_add_str(out, CL_PREFIX);
            c += 2;
        } else if (name_start && strncmp(c, "CL_", 3) == 0) {
            strbuf_add_str(out, CL_PREFIX_UPPER);
            c += 2;
        } else {
            strbuf_add(out, c, 1);
        }
    }
}

void copy_to(emitter_t *e, const char *to) {
    strbuf_add(e->out, e->pos, (size_t)(to - e->pos));
    e->pos = to;
}

// In a generic's copy: text with each whole word that is one of the
// generic's type names (T) written as the version's type. A filled-in
// default value can have one: clamp(x) -> clamp(x, (T)100). The result
// lives until the next call.
static const char *substitute_words(const emitter_t *e, const char *text) {
    static strbuf_t out;
    int any = 0;
    out.len = 0;
    for (const char *c = text; *c;) {
        if (!is_name_char(*c) || (*c >= '0' && *c <= '9')) {
            strbuf_add(&out, c, 1);
            c++;
            continue;
        }
        const char *w = c;
        while (*c && is_name_char(*c)) c++;
        size_t n = (size_t)(c - w);
        const char *with = NULL;
        for (size_t k = 0; k < e->generic->name_count; k++) {
            const token_t *p = &e->toks[e->generic->names[k]];
            if (p->len == n && memcmp(p->start, w, n) == 0) with = e->generic_types[k];
        }
        if (with) {
            strbuf_add_str(&out, with);
            any = 1;
        } else {
            strbuf_add(&out, w, n);
        }
    }
    if (!any) return text;
    strbuf_add(&out, "", 0);                         // (ends it with '\0')
    return out.data;
}

const char *token_replacement(const emitter_t *e, size_t i) {
    if (e->generic) {
        const token_t *t = &e->toks[i];
        if (i == e->generic_name_tok) return e->generic_name;
        for (size_t k = 0; k < e->version->map_count; k++) {   // [T]pair here
            if (e->version->map_tok[k] == i) return e->version->map_text[k];
        }
        if (t->kind == TOK_NAME) {
            for (size_t k = 0; k < e->generic->name_count; k++) {
                const token_t *p = &e->toks[e->generic->names[k]];
                if (p->len == t->len && memcmp(p->start, t->start, t->len) == 0) {
                    return e->generic_types[k];          // T -> int
                }
            }
        }
    }
    const char *r = e->replace ? e->replace[i] : NULL;
    if (r && e->generic) return substitute_words(e, r);
    return r;
}

unsigned line_after(const emitter_t *e, size_t i) {
    const token_t *t = &e->toks[i];
    unsigned line = t->line;
    for (size_t k = 0; k < t->len; k++) {
        if (t->start[k] == '\n') line++;
    }
    return line;
}

void add_line_mark(emitter_t *e, unsigned line) {
    if (e->no_line_marks) {
        strbuf_add_str(e->out, "\n");
        return;
    }
    char buf[32];
    snprintf(buf, sizeof buf, "\n#line %u \"", line);
    strbuf_add_str(e->out, buf);
    strbuf_add_str(e->out, e->path);
    strbuf_add_str(e->out, "\"\n");
}

void copy_tokens(emitter_t *e, size_t first, size_t end) {
    for (size_t i = first; i < end; i++) {
        const token_t *t = &e->toks[i];
        if (e->hidden && e->hidden[i]) {
            // not C (int b = 2: the "= 2"): dropped with the spaces before
            skip_spaces_to(e, t->start);
            e->pos = t->start + t->len;
            continue;
        }
        const char *r = token_replacement(e, i);
        if (!r) {
            copy_to(e, t->start + t->len);
            continue;
        }
        if (strcmp(r, CL_GONE) == 0) {              // not written, spaces kept
            copy_to(e, t->start);
            e->pos = t->start + t->len;
            continue;
        }
        // Spaces around a removed token look odd: "lsb( b)", "set(a , b)".
        // A replacement "" drops the spaces after it, one starting with
        // "," the spaces before it (line endings and comments stay).
        if (r[0] == ',') skip_spaces_to(e, t->start);
        else copy_to(e, t->start);
        strbuf_add_str(e->out, r);
        e->pos = t->start + t->len;
        if (r[0] == '\0' && i + 1 < end) skip_spaces_to(e, e->toks[i + 1].start);
    }
}

void copy_head(emitter_t *e, size_t first, size_t end) {
    size_t from = first;
    for (size_t i = first; i < end; i++) {
        const token_t *t = &e->toks[i];
        if (t->kind != TOK_NAME || token_replacement(e, i) ||
            !(tok_is(t, "inline") || tok_is(t, "__inline") ||
              tok_is(t, "__inline__"))) {
            continue;
        }
        copy_tokens(e, from, i);
        if (i == first) {
            e->pos = t->start + t->len;              // and the space after
            if (i + 1 < end) skip_spaces_to(e, e->toks[i + 1].start);
        } else {
            skip_spaces_to(e, t->start);             // the space before
            e->pos = t->start + t->len;
        }
        from = i + 1;
    }
    copy_tokens(e, from, end);
}

void skip_spaces_to(emitter_t *e, const char *to) {
    for (const char *c = e->pos; c < to; c++) {
        if (*c != ' ' && *c != '\t') {
            copy_to(e, to);
            return;
        }
    }
    e->pos = to;
}

// Does the node have a { in it? Then it gets ( ) around it inside a
// helper call, because a macro argument can't have a comma inside { }:
// cl_rotl((T){1, 2}.x, 3) would break, cl_rotl(((T){1, 2}.x), 3) works.
static int has_brace(const emitter_t *e, const node_t *n) {
    for (size_t i = n->first; i <= n->last; i++) {
        if (e->toks[i].kind == TOK_PUNCT && tok_is(&e->toks[i], "{")) return 1;
    }
    return 0;
}

static void emit_arg(emitter_t *e, node_t *n) {
    int wrap = has_brace(e, n);
    if (wrap) strbuf_add_str(e->out, "(");
    emit_node(e, n);
    if (wrap) strbuf_add_str(e->out, ")");
}

// a <<< n  ->  cl_rotl(a, n)   (see the comment on top of emit.h)
static void emit_rotate(emitter_t *e, node_t *n) {
    const token_t *op = &e->toks[n->op];
    int left = op->start[0] == '<';
    int assign = op->len == 4;               // <<<= or >>>=
    node_t *a = n->kids[0];
    node_t *b = n->kids[1];

    copy_to(e, e->toks[n->first].start);     // the text before the node

    if (assign) {
        add_internal(e, left ? "rotl_set(&(" : "rotr_set(&(");
        emit_node(e, a);
        strbuf_add_str(e->out, ")");
    } else {
        if (n->flags & NEEDS_CONST) {
            add_internal(e, left ? "rotl_const(" : "rotr_const(");
        } else {
            add_internal(e, left ? "rotl(" : "rotr(");
        }
        emit_arg(e, a);
    }

    skip_spaces_to(e, op->start);            // text between a and <<<
    strbuf_add_str(e->out, ", ");
    e->pos = op->start + op->len;            // the <<< itself is dropped
    skip_spaces_to(e, e->toks[b->first].start);
    emit_arg(e, b);
    strbuf_add_str(e->out, ")");
}

int return_type_text(emitter_t *e, const node_t *func, strbuf_t *out) {
    if (!func || func->name == NO_TOKEN) return 0;

    for (size_t i = func->first; i < func->name; i++) {
        const token_t *t = &e->toks[i];

        if (t->kind == TOK_NAME &&
            (tok_is(t, "static") || tok_is(t, "inline") ||
             tok_is(t, "__inline") || tok_is(t, "__inline__") ||
             tok_is(t, "extern") || tok_is(t, "_Noreturn") ||
             tok_is(t, "noreturn"))) {
            continue;
        }
        if (t->kind == TOK_NAME &&
            (tok_is(t, "__attribute__") || tok_is(t, "__declspec"))) {
            // skip the ( ... ) after it
            int depth = 0;
            for (i++; i < func->name; i++) {
                if (tok_is(&e->toks[i], "(")) depth++;
                if (tok_is(&e->toks[i], ")") && --depth == 0) break;
            }
            continue;
        }
        const char *r = token_replacement(e, i);   // T in a generic copy too
        if (r && strncmp(r, "static ", 7) == 0) r += 7;   // static { } block
        if (r && (!*r || strcmp(r, CL_GONE) == 0)) continue;   // [T] of [T]pair
        if (!r && t->kind == TOK_PUNCT && !tok_is(t, "*")) return 0;

        if (out->len) strbuf_add_str(out, " ");
        if (r) strbuf_add_str(out, r);
        else strbuf_add(out, t->start, t->len);
    }
    return out->len > 0;
}

// return { ... };  ->  return (T){ ... };  with T the function's type
static void emit_return_list(emitter_t *e, node_t *n) {
    node_t *list = n->kids[0];
    copy_tokens(e, n->first, list->first);           // return
    copy_to(e, e->toks[list->first].start);
    strbuf_t type = {0};
    if (!return_type_text(e, e->func, &type)) {
        emit_error(e, list->first, "can't tell this function's return type "
                   "for return { ... }; write it: return (type){ ... }");
    } else if (strcmp(type.data, "void") == 0) {
        emit_error(e, list->first, "return { ... } in a function that "
                   "returns void");
    } else {
        strbuf_add_str(e->out, "(");
        strbuf_add(e->out, type.data, type.len);
        strbuf_add_str(e->out, ")");
    }
    strbuf_free(&type);
    emit_node(e, list);
    copy_tokens(e, list->last + 1, n->last + 1);     // ;
}

static void emit_node_inner(emitter_t *e, node_t *n);

void emit_node(emitter_t *e, node_t *n) {
    if (n->kind != NODE_FUNC) {
        emit_node_inner(e, n);
        return;
    }
    node_t *outer = e->func;                         // for return { ... }
    e->func = n;
    emit_node_inner(e, n);
    e->func = outer;
}

static void emit_node_inner(emitter_t *e, node_t *n) {
    if (!(n->flags & NEEDS_REWRITE)) {
        copy_tokens(e, n->first, n->last + 1);
        return;
    }
    if (n->kind == NODE_IMPORT || n->kind == NODE_MODULE) {
        // import: the imported file's code is already in the output
        // (load.c puts it before this file). module: only names change.
        // Keep the line as a comment.
        const token_t *name = &e->toks[n->name];
        // the whole path: net/http (in #import ( ... ) the node starts at it)
        size_t from = tok_is_hash(&e->toks[n->first], "import") ||
                      tok_is_hash(&e->toks[n->first], "module") ? n->first + 1 : n->first;
        copy_to(e, e->toks[n->first].start);
        strbuf_add_str(e->out, n->kind == NODE_IMPORT ? "/* #import " : "/* #module ");
        strbuf_add(e->out, e->toks[from].start,
                   (size_t)(name->start + name->len - e->toks[from].start));
        if (n->name_count) {                       // as alias
            const token_t *alias = &e->toks[n->names[0]];
            strbuf_add_str(e->out, " as ");
            strbuf_add(e->out, alias->start, alias->len);
        }
        strbuf_add_str(e->out, " */");
        e->pos = e->toks[n->last].start + e->toks[n->last].len;
        return;
    }
    if (is_rotate(n, e->toks)) {
        emit_rotate(e, n);
        return;
    }
    if (n->kind == NODE_FUNC && (n->flags & HAS_DEFER)) {
        emit_func_with_defer(e, n);
        return;
    }
    if (n->kind == NODE_RETURN && (n->flags & HAS_RETURN_LIST) &&
        n->kid_count && n->kids[0]->kind == NODE_INIT_LIST) {
        emit_return_list(e, n);
        return;
    }

    // Copy the tokens between the kids as-is; go into kids that need
    // rewriting.
    size_t next = n->first;
    for (size_t i = 0; i < n->kid_count; i++) {
        node_t *kid = n->kids[i];
        if (!(kid->flags & NEEDS_REWRITE)) continue;
        copy_tokens(e, next, kid->first);
        emit_node(e, kid);
        next = kid->last + 1;
    }
    copy_tokens(e, next, n->last + 1);
}

// The name token of version v's item: the function's name, or the
// struct's tag (after struct / union).
size_t version_name_tok(const emitter_t *e, const node_t *item) {
    if (item->kind == NODE_FUNC) return item->name;
    for (size_t i = item->first; i < item->last; i++) {
        if (e->toks[i].kind == TOK_NAME && (tok_is(&e->toks[i], "struct") ||
                                             tok_is(&e->toks[i], "union"))) {
            return i + 1;
        }
    }
    return NO_TOKEN;
}

// Starts writing tokens of version v: T is its type, the name its name.
void begin_version(emitter_t *e, const instance_t *v, size_t name_tok) {
    e->generic = v->def;
    e->version = v;
    e->generic_types = v->types;
    e->generic_name_tok = name_tok;
    e->generic_name = v->name;
}

// Writes the C copy of generic version v (max__int): the function (or
// struct) with T written as int. A #line before it makes errors in the
// copy point at the generic. `prototype`: only the function's head and a
// ; (so versions can call each other in any order). A struct version's
// typedef is written by emit_version_typedef.
static void emit_version_text(emitter_t *e, const instance_t *v, int prototype);

void emitter_init(emitter_t *e, const cl_file_t *f, strbuf_t *out) {
    emitter_t z = {f->path, file_text(f), f->tokens.items, out, file_text(f),
                   f->replace, NULL, 0, NULL, NULL, NULL, 0, NULL, 0, f->hidden,
                   INLINE_AS_WRITTEN};
    *e = z;
}

// A version of a generic from another file (a module): written with that
// file's text, tokens and rewrites (its #line points there too).
void emit_version(emitter_t *e, const instance_t *v, int prototype) {
    const cl_file_t *o = v->owner;
    if (o->tokens.items == e->toks) {
        emit_version_text(e, v, prototype);
        return;
    }
    emitter_t sub;
    emitter_init(&sub, o, e->out);
    sub.no_line_marks = e->no_line_marks;
    sub.inline_way = e->inline_way;
    emit_version_text(&sub, v, prototype);
    if (sub.failed) e->failed = 1;
}

void emit_version_typedef(emitter_t *e, const instance_t *v) {
    const cl_file_t *o = v->owner;
    const node_t *item = v->def->kids[0];
    emitter_t sub;
    emitter_init(&sub, o, e->out);
    const token_t *kw = &sub.toks[version_name_tok(&sub, item) - 1];
    strbuf_add_str(e->out, "typedef ");
    strbuf_add(e->out, kw->start, kw->len);
    strbuf_add_str(e->out, " ");
    strbuf_add_str(e->out, v->name);
    strbuf_add_str(e->out, " ");
    strbuf_add_str(e->out, v->name);
    strbuf_add_str(e->out, ";\n");
}

// Is there "static" or "extern" in tokens first .. end-1?
static int head_has_static(const emitter_t *e, size_t first, size_t end) {
    for (size_t i = first; i < end; i++) {
        const token_t *t = &e->toks[i];
        if (t->kind == TOK_NAME && (tok_is(t, "static") || tok_is(t, "extern"))) {
            return 1;
        }
    }
    return 0;
}

static void emit_version_text(emitter_t *e, const instance_t *v, int prototype) {
    node_t *item = v->def->kids[0];             // the function or the struct
    const token_t *first = &e->toks[item->first];
    size_t name_tok = version_name_tok(e, item);
    add_line_mark(e, first->line);
    for (unsigned c = 1; c < first->col && !e->no_line_marks; c++) {
        strbuf_add_str(e->out, " ");
    }
    if (item->kind == NODE_FUNC && !head_has_static(e, item->first, name_tok) &&
        (v->def->static_block || e->inline_way == INLINE_STATIC)) {
        strbuf_add_str(e->out, "static ");     // static { } block, or inline
    }

    const char *saved = e->pos;
    e->pos = first->start;
    begin_version(e, v, name_tok);
    if (prototype && e->inline_way == INLINE_ONE_COPY) {
        copy_head(e, item->first, item->kids[0]->first);     // no inline
        strbuf_add_str(e->out, ";");
    } else if (prototype) {
        copy_tokens(e, item->first, item->kids[0]->first);   // up to the {
        strbuf_add_str(e->out, ";");
    } else {
        emit_node(e, item);
    }
    e->generic = NULL;
    e->version = NULL;
    e->pos = saved;
}

// The names of the versions written so far, in all files: two files
// using [int]list.t get one copy (in the first, which comes first in the
// C output).
static char **written;
static size_t written_count, written_cap;

int already_written(const char *name) {
    for (size_t i = 0; i < written_count; i++) {
        if (strcmp(written[i], name) == 0) return 1;
    }
    return 0;
}

void note_written(const char *name) {
    if (written_count == written_cap) {
        written_cap = written_cap ? written_cap * 2 : 16;
        char **l = realloc(written, written_cap * sizeof *l);
        if (!l) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        written = l;
    }
    written[written_count++] = (char *)name;     // owned by its file
}

unsigned emit_mark(cl_file_t *f) {
    return mark(f->tree, f->tokens.items, 0);
}

void emit_helpers(strbuf_t *out) {
    add_with_prefix(out, rotate_helpers);
}
