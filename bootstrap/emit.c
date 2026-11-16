#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>

#line 1 "src/emit.c-l"
// Writing the C output: copying tokens, and <<< >>> (rotate).
// defer is in defer.c.

#include "emit_internal.h"
#line 5 "src/emit.c-l"
#include "generics.h"
#line 6 "src/emit.c-l"
#include "typeinfo.h"
#line 8 "src/emit.c-l"
#include <stdio.h>
#line 9 "src/emit.c-l"
#include <stdlib.h>
#line 10 "src/emit.c-l"
#include <string.h>
typedef struct writer_t writer_t;

#line 359 "src/emit.c-l"
// The printer's writer (ty_set_writer): an array's size is written by
// the emitter, with the rewrites inside it.
typedef struct writer_t {
    emitter_t *e;
    node_t *host;
    struct writer_t *outer;
} writer_t;
#line 101 "src/emit.c-l"
static int is_rotate(const node_t *n, const token_t *toks);
#line 110 "src/emit.c-l"
static int decl_needs_const(const node_t *decl, const token_t *toks);
#line 125 "src/emit.c-l"
static unsigned mark(node_t *n, const token_t *toks, int needs_const);
#line 157 "src/emit.c-l"
void emit_error(emitter_t *e, size_t i, const char *msg);
#line 165 "src/emit.c-l"
void add_internal(emitter_t *e, const char *rest);
#line 170 "src/emit.c-l"
static int is_name_char(char c);
#line 177 "src/emit.c-l"
static void add_with_prefix(strbuf_t *out, const char *text);
#line 192 "src/emit.c-l"
void copy_to(emitter_t *e, const char *to);
#line 197 "src/emit.c-l"
const char *token_replacement(const emitter_t *e, size_t i);
#line 207 "src/emit.c-l"
unsigned line_after(const emitter_t *e, size_t i);
#line 216 "src/emit.c-l"
void add_line_mark(emitter_t *e, unsigned line);
#line 228 "src/emit.c-l"
void copy_tokens(emitter_t *e, size_t first, size_t end);
#line 253 "src/emit.c-l"
void copy_head(emitter_t *e, size_t first, size_t end);
#line 275 "src/emit.c-l"
void skip_spaces_to(emitter_t *e, const char *to);
#line 288 "src/emit.c-l"
static int has_brace(const emitter_t *e, const node_t *n);
#line 295 "src/emit.c-l"
static void emit_arg(emitter_t *e, node_t *n);
#line 303 "src/emit.c-l"
static void emit_rotate(emitter_t *e, node_t *n);
#line 339 "src/emit.c-l"
static void emit_range(emitter_t *e, node_t *host, size_t first, size_t end);
#line 353 "src/emit.c-l"
static const type_t *version_type(const emitter_t *e, const type_t *t);
#line 369 "src/emit.c-l"
static int write_tokens(void *ctx, const cl_file_t *f, size_t first, size_t end,
                        strbuf_t *out);
#line 386 "src/emit.c-l"
static void print_parts(emitter_t *e, node_t *host, const type_t *t,
                        const char *name, strbuf_t *leaf, strbuf_t *decl);
#line 397 "src/emit.c-l"
static void add_parts(strbuf_t *out, const strbuf_t *leaf, const strbuf_t *decl);
#line 406 "src/emit.c-l"
static const char *token_lead(const emitter_t *e, size_t i, size_t *len);
#line 417 "src/emit.c-l"
static const char *token_trail(const emitter_t *e, size_t i);
#line 425 "src/emit.c-l"
static const char *token_end(const emitter_t *e, size_t i);
#line 430 "src/emit.c-l"
static void emit_type(emitter_t *e, node_t *n);
#line 446 "src/emit.c-l"
static void emit_instance(emitter_t *e, node_t *n);
#line 468 "src/emit.c-l"
static size_t match_brace(const token_t *toks, size_t open);
#line 480 "src/emit.c-l"
static int field_takes_no_room(emitter_t *e, size_t ff, size_t fe);
#line 494 "src/emit.c-l"
static void emit_with_fields(emitter_t *e, node_t *host, const type_t *base,
                             size_t first, size_t end);
#line 517 "src/emit.c-l"
static int one_leaf(emitter_t *e, node_t *host, const ty_decl_t *d);
#line 533 "src/emit.c-l"
int emit_for_decl(emitter_t *e, node_t *loop);
#line 551 "src/emit.c-l"
void emit_for_end(emitter_t *e, node_t *loop);
#line 561 "src/emit.c-l"
void emit_decl(emitter_t *e, node_t *host, size_t first, size_t end, int opts);
#line 667 "src/emit.c-l"
void emit_head(emitter_t *e, node_t *func, int opts);
#line 674 "src/emit.c-l"
int return_type_text(emitter_t *e, const node_t *func, const char *name,
                     strbuf_t *out);
#line 722 "src/emit.c-l"
static void emit_return_list(emitter_t *e, node_t *n);
#line 743 "src/emit.c-l"
static void emit_node_inner(emitter_t *e, node_t *n);
#line 745 "src/emit.c-l"
void emit_node(emitter_t *e, node_t *n);
#line 758 "src/emit.c-l"
static void lead_of(const emitter_t *e, size_t i, strbuf_t *out);
#line 768 "src/emit.c-l"
static int emit_room(emitter_t *e, node_t *n);
#line 876 "src/emit.c-l"
static void emit_node_inner(emitter_t *e, node_t *n);
#line 963 "src/emit.c-l"
size_t version_name_tok(const emitter_t *e, const node_t *item);
#line 979 "src/emit.c-l"
void begin_version(emitter_t *e, const instance_t *v, size_t name_tok);
#line 986 "src/emit.c-l"
// Writes the C copy of generic version v (max__int): the function (or
// struct) with T written as int. A #line before it makes errors in the
// copy point at the generic. `prototype`: only the function's head and a
// ; (so versions can call each other in any order). A struct version's
// typedef is written by emit_version_typedef.
static void emit_version_text(emitter_t *e, const instance_t *v, int prototype);
#line 993 "src/emit.c-l"
void emitter_init(emitter_t *e, const cl_file_t *f, strbuf_t *out);
#line 1002 "src/emit.c-l"
void emit_version(emitter_t *e, const instance_t *v, int prototype);
#line 1018 "src/emit.c-l"
void emit_version_typedef(emitter_t *e, const instance_t *v);
#line 1034 "src/emit.c-l"
static int head_has_static(const emitter_t *e, size_t first, size_t end);
#line 1044 "src/emit.c-l"
static void emit_version_text(emitter_t *e, const instance_t *v, int prototype);
#line 1077 "src/emit.c-l"
int already_written(const char *name);
#line 1084 "src/emit.c-l"
void note_written(const char *name);
#line 1097 "src/emit.c-l"
unsigned emit_mark(cl_file_t *f);
#line 1102 "src/emit.c-l"
void emit_helpers(strbuf_t *out);
#line 12 "src/emit.c-l"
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
#line 367 "src/emit.c-l"
static writer_t *writing;
#line 1071 "src/emit.c-l"
// The names of the versions written so far, in all files: two files
// using [int]list.t get one copy (in the first, which comes first in the
// C output).
static char **written;
#line 1075 "src/emit.c-l"
static size_t written_count, written_cap;
#line 97 "src/emit.c-l"
// ------------------------------------------------------------------
// Step 1: mark the nodes
// ------------------------------------------------------------------

static int is_rotate(const node_t *n, const token_t *toks) {
    if (n->kind != NODE_BINARY) return 0;
    const token_t *op = &toks[n->op];
    return tok_is(op, "<<<") || tok_is(op, ">>>") ||
           tok_is(op, "<<<=") || tok_is(op, ">>>=");
}
#line 108 "src/emit.c-l"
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
#line 123 "src/emit.c-l"
// Sets HAS_ROTATE, HAS_DEFER and NEEDS_CONST on n and everything inside
// it. Returns the HAS_ROTATE / HAS_DEFER flags found in n.
static unsigned mark(node_t *n, const token_t *toks, int needs_const) {
    if (needs_const) n->flags |= NEEDS_CONST;
    unsigned found = 0;
    if (n->flags & NODE_CLIKE) found |= HAS_CLIKE;
    if (n->room_kind) found |= HAS_ROOM;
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
#line 153 "src/emit.c-l"
// ------------------------------------------------------------------
// Step 2: write the output
// ------------------------------------------------------------------

void emit_error(emitter_t *e, size_t i, const char *msg) {
    if (e->failed) return;
    const token_t *t = &e->toks[i];
    fprintf(stderr, "%s:%u:%u: error: %s\n", e->path, t->line, t->col, msg);
    macro_note(e->path, t);
    e->failed = 1;
}
#line 165 "src/emit.c-l"
void add_internal(emitter_t *e, const char *rest) {
    strbuf_add_str(e->out, CL_PREFIX);
    strbuf_add_str(e->out, rest);
}
#line 170 "src/emit.c-l"
static int is_name_char(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_';
}
#line 175 "src/emit.c-l"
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
#line 192 "src/emit.c-l"
void copy_to(emitter_t *e, const char *to) {
    strbuf_add(e->out, e->pos, (size_t)(to - e->pos));
    e->pos = to;
}
#line 197 "src/emit.c-l"
const char *token_replacement(const emitter_t *e, size_t i) {
    if (e->generic) {
        if (i == e->generic_name_tok) return e->generic_name;
        for (size_t k = 0; k < e->version->map_count; k++) {   // [T]pair here
            if (e->version->map_tok[k] == i) return e->version->map_text[k];
        }
    }
    return e->replace ? e->replace[i] : NULL;
}
#line 207 "src/emit.c-l"
unsigned line_after(const emitter_t *e, size_t i) {
    const token_t *t = &e->toks[i];
    unsigned line = t->line;
    for (size_t k = 0; k < t->len; k++) {
        if (t->start[k] == '\n') line++;
    }
    return line;
}
#line 216 "src/emit.c-l"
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
#line 228 "src/emit.c-l"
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
#line 253 "src/emit.c-l"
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
#line 275 "src/emit.c-l"
void skip_spaces_to(emitter_t *e, const char *to) {
    for (const char *c = e->pos; c < to; c++) {
        if (*c != ' ' && *c != '\t') {
            copy_to(e, to);
            return;
        }
    }
    e->pos = to;
}
#line 285 "src/emit.c-l"
// Does the node have a { in it? Then it gets ( ) around it inside a
// helper call, because a macro argument can't have a comma inside { }:
// cl_rotl((T){1, 2}.x, 3) would break, cl_rotl(((T){1, 2}.x), 3) works.
static int has_brace(const emitter_t *e, const node_t *n) {
    for (size_t i = n->first; i <= n->last; i++) {
        if (e->toks[i].kind == TOK_PUNCT && tok_is(&e->toks[i], "{")) return 1;
    }
    return 0;
}
#line 295 "src/emit.c-l"
static void emit_arg(emitter_t *e, node_t *n) {
    int wrap = has_brace(e, n);
    if (wrap) strbuf_add_str(e->out, "(");
    emit_node(e, n);
    if (wrap) strbuf_add_str(e->out, ")");
}
#line 302 "src/emit.c-l"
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
#line 333 "src/emit.c-l"
// ------------------------------------------------------------------
// Declarations and types written from their type trees (typetree.h)
// ------------------------------------------------------------------

// Tokens first .. end - 1 of node host: copied, going into the kids of
// host (expressions) that need rewriting.
static void emit_range(emitter_t *e, node_t *host, size_t first, size_t end) {
    size_t next = first;
    for (size_t i = 0; host && i < host->kid_count; i++) {
        node_t *kid = host->kids[i];
        if (kid->first < next || kid->last >= end) continue;
        if (!(kid->flags & NEEDS_REWRITE)) continue;
        copy_tokens(e, next, kid->first);
        emit_node(e, kid);
        next = kid->last + 1;
    }
    copy_tokens(e, next, end);
}
#line 352 "src/emit.c-l"
// In a generic's copy: t with T as the version's type.
static const type_t *version_type(const emitter_t *e, const type_t *t) {
    if (!e->version) return t;
    return type_substitute(e->version->owner, e->version->def,
                           (const type_t *const *)e->version->args, t);
}
#line 369 "src/emit.c-l"
static int write_tokens(void *ctx, const cl_file_t *f, size_t first, size_t end,
                        strbuf_t *out) {
    writer_t *w = ctx;
    emitter_t *e = w->e;
    if (f != e->file) return 0;
    strbuf_t *saved_out = e->out;
    const char *saved_pos = e->pos;
    e->out = out;
    e->pos = e->toks[first].start;
    emit_range(e, w->host, first, end);
    e->out = saved_out;
    e->pos = saved_pos;
    return 1;
}
#line 384 "src/emit.c-l"
// The C of type t with a name (or NULL), in two parts (see
// ty_print_parts).
static void print_parts(emitter_t *e, node_t *host, const type_t *t,
                        const char *name, strbuf_t *leaf, strbuf_t *decl) {
    writer_t w = {e, host, writing};
    writing = &w;
    ty_set_writer(write_tokens, &w);
    ty_print_parts(t, name, TY_EMIT, leaf, decl);
    writing = w.outer;
    ty_set_writer(writing ? write_tokens : NULL, writing);
}
#line 396 "src/emit.c-l"
// Adds the two parts as one declaration: "int" + "(*p)[3]".
static void add_parts(strbuf_t *out, const strbuf_t *leaf, const strbuf_t *decl) {
    if (leaf->len) strbuf_add(out, leaf->data, leaf->len);
    if (!decl->len) return;
    if (leaf->len && decl->data[0] != '[') strbuf_add_str(out, " ");
    strbuf_add(out, decl->data, decl->len);
}
#line 404 "src/emit.c-l"
// What an earlier step wrote before token i's own text ("static " in a
// static { } block, "f(&" for a receiver), or NULL. *len: its length.
static const char *token_lead(const emitter_t *e, size_t i, size_t *len) {
    const char *r = token_replacement(e, i);
    const token_t *t = &e->toks[i];
    size_t rl = r ? strlen(r) : 0;
    if (rl <= t->len || memcmp(r + rl - t->len, t->start, t->len) != 0) return NULL;
    if (!strchr(" ;(&*", r[rl - t->len - 1])) return NULL;   // (a module's C name)
    *len = rl - t->len;
    return r;
}
#line 416 "src/emit.c-l"
// ... and after it (", 2)" for default values), or NULL.
static const char *token_trail(const emitter_t *e, size_t i) {
    const char *r = token_replacement(e, i);
    const token_t *t = &e->toks[i];
    size_t rl = r ? strlen(r) : 0;
    if (rl <= t->len || memcmp(r, t->start, t->len) != 0) return NULL;
    return r + t->len;
}
#line 425 "src/emit.c-l"
static const char *token_end(const emitter_t *e, size_t i) {
    return e->toks[i].start + e->toks[i].len;
}
#line 429 "src/emit.c-l"
// A type with no name (a cast, sizeof(T), a type in [ ]).
static void emit_type(emitter_t *e, node_t *n) {
    const type_t *t = version_type(e, type_written(e->file, n->first, n->last + 1));
    if (!t) {
        copy_tokens(e, n->first, n->last + 1);
        return;
    }
    strbuf_t leaf = {0}, decl = {0};
    print_parts(e, n, t, NULL, &leaf, &decl);
    copy_to(e, e->toks[n->first].start);
    add_parts(e->out, &leaf, &decl);
    e->pos = token_end(e, n->last);
    strbuf_free(&leaf);
    strbuf_free(&decl);
}
#line 445 "src/emit.c-l"
// [int]max  ->  max__int
static void emit_instance(emitter_t *e, node_t *n) {
    const cl_file_t *owner;
    const node_t *def = generic_lookup(e->file, n->name, 0, &owner);
    const type_t *types[MAX_TYPE_PARAMS];
    if (!def || !generic_instance_args(e->file, n, owner, def, types, NULL)) {
        copy_tokens(e, n->first, n->last + 1);
        return;
    }
    for (size_t k = 0; k < def->name_count; k++) types[k] = version_type(e, types[k]);
    char *name = generic_version_name_of(owner, def, types);
    size_t len = 0;
    const char *lead = token_lead(e, n->first, &len);
    copy_to(e, e->toks[n->first].start);
    if (lead) strbuf_add(e->out, lead, len);
    strbuf_add_str(e->out, name);
    const char *trail = token_trail(e, n->last);
    if (trail) strbuf_add_str(e->out, trail);
    e->pos = token_end(e, n->last);
    free(name);
}
#line 467 "src/emit.c-l"
// The } of the { at token open.
static size_t match_brace(const token_t *toks, size_t open) {
    int depth = 0;
    for (size_t i = open;; i++) {
        if (toks[i].kind == TOK_EOF) return i;
        if (toks[i].kind != TOK_PUNCT) continue;
        if (tok_is(&toks[i], "{")) depth++;
        if (tok_is(&toks[i], "}") && --depth == 0) return i;
    }
}
#line 478 "src/emit.c-l"
// Does the field declaration ff .. fe - 1 take no room (all its names
// are pointers to a struct with no fields, in this version)?
static int field_takes_no_room(emitter_t *e, size_t ff, size_t fe) {
    ty_decl_t fd;
    if (!type_read_decl(e->file, ff, fe, &fd)) return 0;
    int none = fd.count > 0;
    for (size_t k = 0; k < fd.count; k++) {
        if (!type_takes_no_room(version_type(e, fd.names[k].type))) none = 0;
    }
    ty_decl_free(&fd);
    return none;
}
#line 491 "src/emit.c-l"
// Tokens first .. end - 1 of a declaration with the struct / union body
// of its type (base) in them: copied, each field as a declaration of
// its own.
static void emit_with_fields(emitter_t *e, node_t *host, const type_t *base,
                             size_t first, size_t end) {
    size_t next = first;
    if (base->body != NO_TOKEN && base->body >= first && base->body < end &&
        base->tag != TAG_ENUM) {
        size_t pos = base->body + 1, ff, fe;
        while (ty_next_field(e->file, &pos, &ff, &fe)) {
            emit_range(e, host, next, ff);
            if (field_takes_no_room(e, ff, fe)) {   // heap *alloc: left out
                skip_spaces_to(e, e->toks[ff].start);
                e->pos = token_end(e, fe - 1);
            } else {
                emit_decl(e, host, ff, fe, 0);
            }
            next = fe;
        }
    }
    emit_range(e, host, next, end);
}
#line 514 "src/emit.c-l"
// Can declaration d be one C declaration: do all its names have the
// same words before them (slice__int s, t)? (int s[..], i is a slice and
// an int.)
static int one_leaf(emitter_t *e, node_t *host, const ty_decl_t *d) {
    strbuf_t leaf0 = {0};
    int same = 1;
    for (size_t k = 0; k < d->count && same; k++) {
        strbuf_t leaf = {0}, decl = {0};
        print_parts(e, host, version_type(e, d->names[k].type), NULL, &leaf, &decl);
        if (k == 0) strbuf_add(&leaf0, leaf.data ? leaf.data : "", leaf.len);
        else same = leaf.len == leaf0.len &&
                    (!leaf.len || memcmp(leaf.data, leaf0.data, leaf.len) == 0);
        strbuf_free(&leaf);
        strbuf_free(&decl);
    }
    strbuf_free(&leaf0);
    return same;
}
#line 533 "src/emit.c-l"
int emit_for_decl(emitter_t *e, node_t *loop) {
    node_t *decl = loop->kid_count ? loop->kids[0] : NULL;
    if (!decl || decl->kind != NODE_DECL || !(decl->flags & NODE_CLIKE)) return 0;
    ty_decl_t d;
    if (!type_read_decl(e->file, decl->first, decl->last + 1, &d)) return 0;
    int one = one_leaf(e, decl, &d);
    ty_decl_free(&d);
    if (one) return 0;
    // a block around the loop, with the declarations first
    copy_to(e, e->toks[loop->first].start);
    strbuf_add_str(e->out, "{ ");
    e->pos = e->toks[decl->first].start;
    emit_decl(e, decl, decl->first, decl->last + 1, DECL_SPLIT);
    strbuf_add_str(e->out, " for (;");
    e->pos = token_end(e, decl->last);
    return 1;
}
#line 551 "src/emit.c-l"
void emit_for_end(emitter_t *e, node_t *loop) {
    // (the ; of a body like  i++;  comes after the for's last token)
    const node_t *body = loop->kids[loop->kid_count - 1];
    if (body->last == loop->last && body->kind >= NODE_NAME &&
        tok_is(&e->toks[loop->last + 1], ";")) {
        copy_tokens(e, loop->last + 1, loop->last + 2);
    }
    strbuf_add_str(e->out, " }");
}
#line 561 "src/emit.c-l"
void emit_decl(emitter_t *e, node_t *host, size_t first, size_t end, int opts) {
    const token_t *toks = e->toks;
    ty_decl_t d;
    if (!type_read_decl(e->file, first, end, &d)) {
        emit_range(e, host, first, end);
        return;
    }
    int clike = 0;
    for (size_t k = 0; k < d.count; k++) {
        if (ty_is_clike(d.names[k].type)) clike = 1;
    }
    if (!clike && d.count == 0 && d.base->body != NO_TOKEN && d.base->tag == TAG_STRUCT) {
        // struct heap {};  no fields: not written (C has no empty struct)
        size_t pos = d.base->body + 1, ff, fe;
        if (!ty_next_field(e->file, &pos, &ff, &fe)) {
            copy_to(e, toks[first].start);
            e->pos = token_end(e, end - 1);
            ty_decl_free(&d);
            return;
        }
    }
    if (!clike) {
        // plain C: copied (the fields of a struct body can be c-like)
        emit_with_fields(e, host, d.base, first, end);
        ty_decl_free(&d);
        return;
    }

    // static, typedef, attributes: before each name
    strbuf_t storage = {0};
    if ((opts & DECL_EXTERN) && !(d.storage & TS_EXTERN)) strbuf_add_str(&storage, "extern");
    {
        strbuf_t words = {0};
        ty_storage_words(d.base, opts & DECL_NO_INLINE, &words);
        if (words.len) {
            if (storage.len) strbuf_add_str(&storage, " ");
            strbuf_add(&storage, words.data, words.len);
        }
        strbuf_free(&words);
    }
    // for (int s[..] = a, t[..] = b; ...): C allows one declaration there
    int one = first >= 2 && tok_is(&toks[first - 1], "(") &&
              tok_is(&toks[first - 2], "for") && !(opts & DECL_SPLIT);
    // struct p { ... } a[..], b;  the struct first, on its own
    int body = d.base->body != NO_TOKEN;
    size_t word = first;
    if (body) {
        word = d.base->body;
        while (word > first && !(tok_is(&toks[word], "struct") || tok_is(&toks[word], "union") ||
                                 tok_is(&toks[word], "enum"))) {
            word--;
        }
    }
    size_t lead_len = 0;
    const char *lead = token_lead(e, first, &lead_len);
    copy_to(e, toks[first].start);
    if (lead && !(body && word == first)) strbuf_add(e->out, lead, lead_len);
    if (body) {                      // (its first token has the lead too)
        e->pos = toks[word].start;
        emit_with_fields(e, host, d.base, word, match_brace(toks, d.base->body) + 1);
    }

    for (size_t k = 0; k < d.count; k++) {
        const ty_name_t *n = &d.names[k];
        strbuf_t name = {0}, leaf = {0}, decl = {0};
        if (n->name != NO_TOKEN) {
            const char *r = token_replacement(e, n->name);
            if (r) strbuf_add_str(&name, r);
            else strbuf_add(&name, toks[n->name].start, toks[n->name].len);
        }
        print_parts(e, host, version_type(e, n->type), name.data, &leaf, &decl);
        if (k > 0) {
            // the , before it: each name is its own declaration
            strbuf_add_str(e->out, one ? "," : ";");
            size_t before = e->out->len;
            e->pos = token_end(e, d.names[k - 1].tail_end);
            skip_spaces_to(e, toks[n->first].start);
            if (e->out->len == before) strbuf_add_str(e->out, " ");
        } else if (body) {
            strbuf_add_str(e->out, "; ");
        }
        if (k == 0 || !one) {
            if (storage.len) {
                strbuf_add(e->out, storage.data, storage.len);
                strbuf_add_str(e->out, " ");
            }
            add_parts(e->out, &leaf, &decl);
        } else if (decl.len) {
            strbuf_add(e->out, decl.data, decl.len);
        }
        strbuf_free(&name);
        strbuf_free(&leaf);
        strbuf_free(&decl);

        // then what follows it: = 1, : 3 (the value, unless left out)
        size_t tail_end = n->tail_end;
        if ((opts & DECL_NO_VALUES) && n->value != NO_TOKEN) tail_end = n->value;
        if (n->end > first) e->pos = token_end(e, n->end - 1);
        emit_range(e, host, n->end, tail_end);
        if (tail_end != n->tail_end) e->pos = token_end(e, n->tail_end - 1);
    }
    emit_range(e, host, d.names[d.count - 1].tail_end, end);   // the ;
    strbuf_free(&storage);
    ty_decl_free(&d);
}
#line 667 "src/emit.c-l"
void emit_head(emitter_t *e, node_t *func, int opts) {
    size_t end = func->kids[0]->first;
    if (func->flags & NODE_CLIKE) emit_decl(e, func, func->first, end, opts);
    else if (opts & DECL_NO_INLINE) copy_head(e, func->first, end);
    else copy_tokens(e, func->first, end);
}
#line 674 "src/emit.c-l"
int return_type_text(emitter_t *e, const node_t *func, const char *name,
                     strbuf_t *out) {
    if (!func || func->name == NO_TOKEN) return 0;
    if (func->flags & NODE_CLIKE) {                  // from its type tree
        const type_t *t = version_type(e, type_of_item(e->file, func, func->name));
        if (!t || t->kind != TY_FUNC) return 0;
        ty_print(t->elem, name, TY_EMIT, out);
        return out->len > 0;
    }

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
        if (r && !*r) continue;
        if (!r && t->kind == TOK_PUNCT && !tok_is(t, "*")) return 0;

        if (out->len) strbuf_add_str(out, " ");
        if (r) strbuf_add_str(out, r);
        else strbuf_add(out, t->start, t->len);
    }
    if (!out->len) return 0;
    if (name) {
        strbuf_add_str(out, " ");
        strbuf_add_str(out, name);
    }
    return 1;
}
#line 721 "src/emit.c-l"
// return { ... };  ->  return (T){ ... };  with T the function's type
static void emit_return_list(emitter_t *e, node_t *n) {
    node_t *list = n->kids[0];
    copy_tokens(e, n->first, list->first);           // return
    copy_to(e, e->toks[list->first].start);
    strbuf_t type = {0};
    if (!return_type_text(e, e->func, NULL, &type)) {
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
#line 745 "src/emit.c-l"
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
#line 756 "src/emit.c-l"
// What an earlier rewrite wrote before token i ("grow__int(" for a
// receiver), or "".
static void lead_of(const emitter_t *e, size_t i, strbuf_t *out) {
    size_t len = 0;
    const char *lead = token_lead(e, i, &len);
    if (lead) strbuf_add(out, lead, len);
}
#line 764 "src/emit.c-l"
// A field that takes no room (types.c marked it, node_t.room), in this
// version: x.f is ((T *)0) (x is not worked out), x.f = v is (void)(v),
// a { } list leaves out its item. Returns 0 if it has room after all
// (this version's type isn't empty): then n is written as usual.
static int emit_room(emitter_t *e, node_t *n) {
    const type_t *t = version_type(e, n->room);
    const token_t *toks = e->toks;
    if (n->room_kind == ROOM_READ || n->room_kind == ROOM_WRITE) {
        if (!type_takes_no_room(t)) return 0;
        const type_t *r = type_real(t);
        if (!r || r->kind != TY_POINTER) {
            emit_error(e, n->first, "a field that is a struct with no fields "
                       "holds nothing: use a pointer to it");
            return 1;
        }
        strbuf_t lead = {0};
        lead_of(e, n->first, &lead);
        copy_to(e, toks[n->first].start);
        if (lead.len) strbuf_add(e->out, lead.data, lead.len);
        strbuf_free(&lead);
        if (n->room_kind == ROOM_READ) {         // ((heap *)0)
            strbuf_t c = {0};
            type_c_spelling(t, &c);
            strbuf_add_str(e->out, "((");
            strbuf_add(e->out, c.data ? c.data : "void *", c.len);
            strbuf_add_str(e->out, ")0)");
            strbuf_free(&c);
            const char *trail = token_trail(e, n->last);
            if (trail) strbuf_add_str(e->out, trail);
            e->pos = token_end(e, n->last);
            return 1;
        }
        node_t *value = n->kids[1];              // (void)(v)
        strbuf_add_str(e->out, "(void)(");
        e->pos = toks[value->first].start;
        emit_node(e, value);
        copy_to(e, token_end(e, value->last));
        strbuf_add_str(e->out, ")");
        const char *trail = token_trail(e, n->last);
        if (trail && n->last != value->last) strbuf_add_str(e->out, trail);
        e->pos = token_end(e, n->last);
        return 1;
    }

    // a { } list of a struct: its fields in order, which ones are left out
    const type_t *r = type_real(t);
    const cl_file_t *g;
    size_t open, close;
    if (!r || !type_struct_body(r, &g, &open, &close)) return 0;
    char drop[256];
    size_t names[256];
    size_t count = 0, pos = open + 1, ff, fe;
    int any = 0;
    while (count < 256 && ty_next_field(g, &pos, &ff, &fe)) {
        ty_decl_t d;
        if (!type_read_decl(g, ff, fe, &d)) return 0;
        for (size_t k = 0; k < d.count && count < 256; k++) {
            if (d.names[k].name == NO_TOKEN) continue;
            const type_t *ft = type_field(r, &g->tokens.items[d.names[k].name]);
            names[count] = d.names[k].name;
            drop[count] = (char)type_takes_no_room(ft);
            if (drop[count]) any = 1;
            count++;
        }
        ty_decl_free(&d);
    }
    if (!any) return 0;
    size_t next = n->first, at = 0;
    int lost = 0;                                // a [2] = designator: stop
    int kept = 0;
    for (size_t i = 0; i < n->kid_count; i++) {
        node_t *kid = n->kids[i];
        if (kid->kind == NODE_DESIGNATED) {
            const token_t *d0 = &toks[kid->first];
            if (tok_is(d0, ".") && toks[kid->first + 1].kind == TOK_NAME) {
                size_t k;
                for (k = 0; k < count; k++) {
                    const token_t *nm = &g->tokens.items[names[k]];
                    if (nm->len == toks[kid->first + 1].len &&
                        memcmp(nm->start, toks[kid->first + 1].start, nm->len) == 0) {
                        break;
                    }
                }
                at = k;
            } else {
                lost = 1;
            }
        }
        int out = !lost && at < count && drop[at];
        at++;
        if (out) {                               // this item is left out
            copy_tokens(e, next, kid->first);
            size_t end = kid->last + 1;
            if (end < n->last && tok_is(&toks[end], ",")) end++;
            e->pos = token_end(e, end - 1);
            next = end;
            continue;
        }
        copy_tokens(e, next, kid->first);
        emit_node(e, kid);
        next = kid->last + 1;
        kept = 1;
    }
    if (!kept && n->kid_count) {                 // all left out: { 0 }
        copy_to(e, toks[n->last].start);
        strbuf_add_str(e->out, "0 ");
        next = n->last;
    }
    copy_tokens(e, next, n->last + 1);
    return 1;
}
#line 876 "src/emit.c-l"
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
    if (n->room_kind && emit_room(e, n)) return;   // a field with no room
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
    // c-like types: written from their type trees
    if (n->flags & NODE_CLIKE) {
        if (n->kind == NODE_TYPE) {
            emit_type(e, n);
            return;
        }
        if (n->kind == NODE_INSTANCE) {
            emit_instance(e, n);
            return;
        }
        if (n->kind == NODE_DECL) {
            emit_decl(e, n, n->first, n->last + 1, 0);
            return;
        }
    }

    // Copy the tokens between the kids as-is; go into kids that need
    // rewriting.
    size_t next = n->first;
    if (n->kind == NODE_FUNC && (n->flags & NODE_CLIKE)) {
        emit_head(e, n, 0);
        next = n->kids[0]->first;
    }
    if (n->kind == NODE_FOR && emit_for_decl(e, n)) {    // { int i; for (; ...
        next = n->kids[0]->last + 1;
        for (size_t i = 1; i < n->kid_count; i++) {
            node_t *kid = n->kids[i];
            copy_tokens(e, next, kid->first);
            emit_node(e, kid);
            next = kid->last + 1;
        }
        copy_tokens(e, next, n->last + 1);
        emit_for_end(e, n);
        return;
    }
    for (size_t i = 0; i < n->kid_count; i++) {
        node_t *kid = n->kids[i];
        if (!(kid->flags & NEEDS_REWRITE)) continue;
        copy_tokens(e, next, kid->first);
        emit_node(e, kid);
        next = kid->last + 1;
    }
    copy_tokens(e, next, n->last + 1);
}
#line 961 "src/emit.c-l"
// The name token of version v's item: the function's name, or the
// struct's tag (after struct / union).
size_t version_name_tok(const emitter_t *e, const node_t *item) {
    if (item->kind == NODE_FUNC) return item->name;
    if (item->kind == NODE_DECL && item->name_count == 1 &&
        tok_is(&e->toks[item->first], "typedef")) {
        return item->names[0];                       // typedef ... name;
    }
    for (size_t i = item->first; i < item->last; i++) {
        if (e->toks[i].kind == TOK_NAME && (tok_is(&e->toks[i], "struct") ||
                                             tok_is(&e->toks[i], "union"))) {
            return i + 1;
        }
    }
    return NO_TOKEN;
}
#line 978 "src/emit.c-l"
// Starts writing tokens of version v: T is its type, the name its name.
void begin_version(emitter_t *e, const instance_t *v, size_t name_tok) {
    e->generic = v->def;
    e->version = v;
    e->generic_name_tok = name_tok;
    e->generic_name = v->name;
}
#line 993 "src/emit.c-l"
void emitter_init(emitter_t *e, const cl_file_t *f, strbuf_t *out) {
    emitter_t z = {f, f->path, file_text(f), f->tokens.items, out, file_text(f),
                   f->replace, NULL, 0, NULL, NULL, 0, NULL, 0, f->hidden,
                   INLINE_AS_WRITTEN};
    *e = z;
}
#line 1000 "src/emit.c-l"
// A version of a generic from another file (a module): written with that
// file's text, tokens and rewrites (its #line points there too).
void emit_version(emitter_t *e, const instance_t *v, int prototype) {
    const cl_file_t *o = v->owner;
    // (a generic of a file that is not written here, like clc's slices)
    if (!o->marked) emit_mark((cl_file_t *)o);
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
#line 1018 "src/emit.c-l"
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
#line 1033 "src/emit.c-l"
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
#line 1044 "src/emit.c-l"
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
    if (prototype) {                 // up to the {
        emit_head(e, item, e->inline_way == INLINE_ONE_COPY ? DECL_NO_INLINE : 0);
        strbuf_add_str(e->out, ";");
    } else {
        emit_node(e, item);
    }
    e->generic = NULL;
    e->version = NULL;
    e->pos = saved;
}
#line 1077 "src/emit.c-l"
int already_written(const char *name) {
    for (size_t i = 0; i < written_count; i++) {
        if (strcmp(written[i], name) == 0) return 1;
    }
    return 0;
}
#line 1084 "src/emit.c-l"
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
#line 1097 "src/emit.c-l"
unsigned emit_mark(cl_file_t *f) {
    f->marked = 1;
    return mark(f->tree, f->tokens.items, 0);
}
#line 1102 "src/emit.c-l"
void emit_helpers(strbuf_t *out) {
    add_with_prefix(out, rotate_helpers);
}
