#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>

#line 1 "src/expr.c-l"
// Expressions: builds a tree that follows C's operator precedence, so
// x + a <<< 3 is (x + a) <<< 3.
//
// Precedence, from loosest to tightest:
//     ,
//     = += -= ... <<<= >>>=      (right to left)
//     ? :                        (right to left)
//     ||
//     &&
//     |
//     ^
//     &
//     == !=
//     < > <= >=
//     << >> <<< >>>
//     + - $name                  ($name: namespace function as operator)
//     * / %
//     prefix: - ! ~ * & ++ -- $name sizeof (type)
//     postfix: f() a[i] a.x a->x ++ --

#include "parser_internal.h"
#line 23 "src/expr.c-l"
#include <string.h>
#line 25 "src/expr.c-l"
#include <stdio.h>

#line 27 "src/expr.c-l"
enum {
    PREC_NONE = 0,
    PREC_COMMA,
    PREC_ASSIGN,
    PREC_TERNARY,
    PREC_OR,
    PREC_AND,
    PREC_BITOR,
    PREC_XOR,
    PREC_BITAND,
    PREC_EQUAL,
    PREC_COMPARE,
    PREC_SHIFT,
    PREC_ADD,
    PREC_MUL,
};
#line 44 "src/expr.c-l"
static const struct {
    const char *op;
    int prec;
} binary_ops[] = {
    {",", PREC_COMMA},
    {"=", PREC_ASSIGN}, {"+=", PREC_ASSIGN}, {"-=", PREC_ASSIGN},
    {"*=", PREC_ASSIGN}, {"/=", PREC_ASSIGN}, {"%=", PREC_ASSIGN},
    {"<<=", PREC_ASSIGN}, {">>=", PREC_ASSIGN}, {"&=", PREC_ASSIGN},
    {"^=", PREC_ASSIGN}, {"|=", PREC_ASSIGN},
    {"<<<=", PREC_ASSIGN}, {">>>=", PREC_ASSIGN},
    {"?", PREC_TERNARY},
    {"||", PREC_OR},
    {"&&", PREC_AND},
    {"|", PREC_BITOR},
    {"^", PREC_XOR},
    {"&", PREC_BITAND},
    {"==", PREC_EQUAL}, {"!=", PREC_EQUAL},
    {"<", PREC_COMPARE}, {">", PREC_COMPARE},
    {"<=", PREC_COMPARE}, {">=", PREC_COMPARE},
    {"<<", PREC_SHIFT}, {">>", PREC_SHIFT},
    {"<<<", PREC_SHIFT}, {">>>", PREC_SHIFT},
    {"+", PREC_ADD}, {"-", PREC_ADD},
    {"*", PREC_MUL}, {"/", PREC_MUL}, {"%", PREC_MUL},
};
#line 69 "src/expr.c-l"
static node_t *parse_binary(parser_t *p, size_t *pos, int min_prec);
#line 70 "src/expr.c-l"
static node_t *parse_unary(parser_t *p, size_t *pos);
#line 71 "src/expr.c-l"
static node_t *parse_initializer(parser_t *p, size_t *pos);
#line 75 "src/expr.c-l"
static int binary_prec(const token_t *t);
#line 84 "src/expr.c-l"
static int is_prefix_op(const token_t *t);
#line 94 "src/expr.c-l"
static void error_in_expr(const parser_t *p, size_t i, const char *before);
#line 108 "src/expr.c-l"
static int skip_lines(const parser_t *p, size_t *i);
#line 133 "src/expr.c-l"
static int is_cast(const parser_t *p, size_t open, size_t close);
#line 167 "src/expr.c-l"
static int arg_is_type(const parser_t *p, size_t i);
#line 179 "src/expr.c-l"
int block_arg(const parser_t *p, size_t i);
#line 190 "src/expr.c-l"
static node_t *parse_init_list(parser_t *p, size_t *pos);
#line 242 "src/expr.c-l"
static node_t *parse_initializer(parser_t *p, size_t *pos);
#line 248 "src/expr.c-l"
static node_t *parse_generic(parser_t *p, size_t *pos);
#line 302 "src/expr.c-l"
static size_t paren_end(const parser_t *p, size_t open);
#line 316 "src/expr.c-l"
static size_t string_run(const parser_t *p, size_t i);
#line 347 "src/expr.c-l"
static node_t *parse_primary(parser_t *p, size_t *pos);
#line 408 "src/expr.c-l"
static int slice_ahead(parser_t *p, size_t open);
#line 423 "src/expr.c-l"
static node_t *parse_slice(parser_t *p, size_t *pos, node_t *n);
#line 462 "src/expr.c-l"
static node_t *parse_postfix(parser_t *p, size_t *pos, node_t *n);
#line 555 "src/expr.c-l"
static node_t *parse_instance(parser_t *p, size_t *pos);
#line 589 "src/expr.c-l"
static node_t *parse_unary(parser_t *p, size_t *pos);
#line 684 "src/expr.c-l"
static node_t *parse_binary(parser_t *p, size_t *pos, int min_prec);
#line 735 "src/expr.c-l"
static node_t *parse_range(parser_t *p, size_t first, size_t last, int init);
#line 758 "src/expr.c-l"
node_t *parse_expr_range(parser_t *p, size_t first, size_t last);
#line 762 "src/expr.c-l"
node_t *parse_init_range(parser_t *p, size_t first, size_t last);
#line 766 "src/expr.c-l"
node_t *parse_call_only(parser_t *p, size_t first, size_t last);
#line 73 "src/expr.c-l"
// The precedence of token t as an operator between two values, or
// PREC_NONE if it is not one.
static int binary_prec(const token_t *t) {
    if (t->kind == TOK_OPNAME) return PREC_ADD;   // a $set b
    if (t->kind != TOK_PUNCT) return PREC_NONE;
    for (size_t i = 0; i < sizeof binary_ops / sizeof binary_ops[0]; i++) {
        if (tok_is(t, binary_ops[i].op)) return binary_ops[i].prec;
    }
    return PREC_NONE;
}
#line 84 "src/expr.c-l"
static int is_prefix_op(const token_t *t) {
    if (t->kind == TOK_OPNAME) return 1;          // $lsb b
    // && is GNU C's label address: &&done (for goto *p)
    static const char *ops[] = {"+", "-", "!", "~", "*", "&", "++", "--", "&&"};
    for (size_t i = 0; i < sizeof ops / sizeof ops[0]; i++) {
        if (is_punct(t, ops[i])) return 1;
    }
    return 0;
}
#line 94 "src/expr.c-l"
static void error_in_expr(const parser_t *p, size_t i, const char *before) {
    if (p->toks[i].kind == TOK_DIRECTIVE) {
        error_at(p, i, "a # line in the middle of an expression isn't "
                 "supported yet (only between the items of a { } list or "
                 "of a call's arguments)");
    } else {
        error_tok(p, i, before, "");
    }
}
#line 104 "src/expr.c-l"
// Skips # lines at *i (an #ifdef around items of a { } list or of a
// call's arguments; they are written to C as they are). Returns 1 if one
// was #else / #elif: the next item is then another choice for the same
// place, so no , is needed before it.
static int skip_lines(const parser_t *p, size_t *i) {
    int other = 0;
    while (p->toks[*i].kind == TOK_DIRECTIVE) {
        const token_t *t = &p->toks[*i];
        const char *c = t->start + 1, *end = t->start + t->len;
        while (c < end && (*c == ' ' || *c == '\t')) c++;
        if ((end - c >= 4 && memcmp(c, "else", 4) == 0) ||
            (end - c >= 4 && memcmp(c, "elif", 4) == 0)) {
            other = 1;
        }
        (*i)++;
    }
    return other;
}
#line 123 "src/expr.c-l"
// Is the ( at `open` (closed at `close`) a cast, like (int)x?
//
//   (int ...) (struct ...) (const ...) (point_t)   yes: known type words
//   (name *) (name **)                             yes: only a type ends in *
//   (name) followed by a value: (size_t)n (uint64_t)1 (T)(x)
//                                                  yes
//   (name) followed by - + * &: (a) - b            no: read as a - b
//
// Types from #include files (size_t, uint64_t) are not known, so the
// last two rules guess from the shape.
static int is_cast(const parser_t *p, size_t open, size_t close) {
    size_t i = open + 1;
    if (i == close) return 0;
    if (is_param_name(p, &p->toks[i])) {
        // a generic's name can be a value too ([int, 4]: shrink): (T *)p
        // and (T)x are casts, (shrink > 0) and (shrink) + 1 are not
        size_t j = i + 1;
        while (j < close && is_punct(&p->toks[j], "*")) j++;
        if (j != close) return 0;
        if (j > i + 1) return 1;
        const token_t *next = &p->toks[close + 1];
        return next->kind == TOK_NAME || next->kind == TOK_NUMBER ||
               next->kind == TOK_STRING || next->kind == TOK_CHAR ||
               is_punct(next, "(") || is_punct(next, "~") || is_punct(next, "!") ||
               is_punct(next, "{") || is_punct(next, "-") || is_punct(next, "+") ||
               is_punct(next, "*") || is_punct(next, "&");
    }
    if (starts_type(p, i)) return 1;
    if (p->toks[i].kind != TOK_NAME) return 0;

    size_t j = i + 1;
    if (j == close) {
        const token_t *next = &p->toks[close + 1];
        return next->kind == TOK_NAME || next->kind == TOK_NUMBER ||
               next->kind == TOK_STRING || next->kind == TOK_CHAR ||
               is_punct(next, "(") || is_punct(next, "~") ||
               is_punct(next, "!") || is_punct(next, "{");
    }
    while (j < close && is_punct(&p->toks[j], "*")) j++;
    return j == close;
}
#line 165 "src/expr.c-l"
// Is a type (not a value) the argument starting at i? For things like
// va_arg(ap, char *) or offsetof(struct point, x).
static int arg_is_type(const parser_t *p, size_t i) {
    if (starts_type(p, i)) return 1;
    if (p->toks[i].kind != TOK_NAME) return 0;

    size_t j = i + 1;
    if (!is_punct(&p->toks[j], "*")) return 0;
    while (is_punct(&p->toks[j], "*")) j++;
    return is_punct(&p->toks[j], ",") || is_punct(&p->toks[j], ")");
}
#line 177 "src/expr.c-l"
// Is the argument at i a block of statements, { x++; }, given to a
// macro? (A { } with a ; anywhere in it: a list, { 1, 2 }, has none.)
int block_arg(const parser_t *p, size_t i) {
    if (!is_punct(&p->toks[i], "{")) return 0;
    size_t close = match_group(p, i);
    if (close == NO_TOKEN) return 0;
    for (size_t k = i + 1; k < close; k++) {
        if (is_punct(&p->toks[k], ";")) return 1;
    }
    return 0;
}
#line 189 "src/expr.c-l"
// { a, .x = b, [2] = c, }  at *pos
static node_t *parse_init_list(parser_t *p, size_t *pos) {
    size_t open = *pos;
    size_t close = match_group(p, open);
    if (close == NO_TOKEN) return NULL;

    node_t *list = new_node(NODE_INIT_LIST, open, close);
    size_t i = open + 1;

    for (;;) {
        node_t *item;
        skip_lines(p, &i);                     // #ifdef X  before an item
        if (i >= close) break;

        // [2] = x is a designator; [int]max(...) (a name after ]) is a
        // generic's version
        int generic = is_punct(&p->toks[i], "[") &&
                      p->toks[match_group(p, i) + 1].kind == TOK_NAME;
        if ((is_punct(&p->toks[i], ".") && p->toks[i + 1].kind == TOK_NAME) ||
            (is_punct(&p->toks[i], "[") && !generic)) {
            // .x = value   [2] = value   .a.b[1] = value
            size_t eq = find_stop(p, i, "=", ",");
            if (eq == NO_TOKEN || !expect(p, eq, "=")) goto fail;
            size_t v = eq + 1;
            node_t *value = parse_initializer(p, &v);
            if (!value) goto fail;
            item = new_node(NODE_DESIGNATED, i, value->last);
            item->op = eq;
            add_kid(item, value);
            i = v;
        } else {
            item = parse_initializer(p, &i);
            if (!item) goto fail;
        }
        add_kid(list, item);

        int other = skip_lines(p, &i);         // #else: another choice
        if (i == close) break;
        if (other && !is_punct(&p->toks[i], ",")) continue;
        if (!expect(p, i, ",")) goto fail;
        i++;                       // a , right before } is fine too
    }

    *pos = close + 1;
    return list;

fail:
    node_free(list);
    return NULL;
}
#line 240 "src/expr.c-l"
// A value after =, or inside { }: either { ... } or an expression
// without top-level commas.
static node_t *parse_initializer(parser_t *p, size_t *pos) {
    if (is_punct(&p->toks[*pos], "{")) return parse_init_list(p, pos);
    return parse_binary(p, pos, PREC_ASSIGN);
}
#line 247 "src/expr.c-l"
// _Generic ( value , type : a , default : b )  at *pos
static node_t *parse_generic(parser_t *p, size_t *pos) {
    size_t start = *pos;
    size_t open = start + 1;
    if (!is_punct(&p->toks[open], "(")) {
        error_tok(p, open, "expected '(' after _Generic, found ", "");
        return NULL;
    }
    size_t close = match_group(p, open);
    if (close == NO_TOKEN) return NULL;

    node_t *g = new_node(NODE_GENERIC, start, close);
    size_t i = open + 1;
    node_t *value = parse_binary(p, &i, PREC_ASSIGN);
    if (!value) goto fail;
    add_kid(g, value);

    while (i < close) {
        if (!expect(p, i, ",")) goto fail;
        i++;
        size_t case_start = i;
        node_t *c = new_node(NODE_GENERIC_CASE, i, i);
        add_kid(g, c);

        if (is_name(&p->toks[i], "default")) {
            c->name = i;
            i++;
        } else {
            size_t colon = find_stop(p, i, ":", NULL);
            if (colon == NO_TOKEN || !expect(p, colon, ":")) goto fail;
            if (colon == i) {
                error_at(p, colon, "expected a type before ':'");
                goto fail;
            }
            add_kid(c, new_node(NODE_TYPE, i, colon - 1));
            i = colon;
        }
        if (!expect(p, i, ":")) goto fail;
        i++;
        node_t *result = parse_binary(p, &i, PREC_ASSIGN);
        if (!result) goto fail;
        add_kid(c, result);
        c->first = case_start;
        c->last = result->last;
    }

    *pos = close + 1;
    return g;

fail:
    node_free(g);
    return NULL;
}
#line 301 "src/expr.c-l"
// The ) of the ( at token open (or the end of the file).
static size_t paren_end(const parser_t *p, size_t open) {
    int depth = 0;
    for (size_t i = open;; i++) {
        if (p->toks[i].kind == TOK_EOF) return i;
        if (is_punct(&p->toks[i], "(")) depth++;
        if (is_punct(&p->toks[i], ")") && --depth == 0) return i;
    }
}
#line 311 "src/expr.c-l"
// Strings next to each other are one string, also with macros between,
// before or after them: "%" PRIu64 "\n",  PREFIX "x",  "x=" FMT,
// "a" STR(b) "c" (a name right next to a string can only be a macro).
// The run starting at token i: its last token, or NO_TOKEN if it is no
// such run (a name with no string next to it).
static size_t string_run(const parser_t *p, size_t i) {
    size_t last = NO_TOKEN;
    int strings = 0;
    for (size_t j = i;;) {
        const token_t *t = &p->toks[j];
        if (t->kind == TOK_STRING) {
            strings++;
            last = j++;
        } else if (t->kind == TOK_NAME && !is_type_word(t) &&
                   (strings || p->toks[j + 1].kind == TOK_STRING ||
                    (is_punct(&p->toks[j + 1], "(") &&
                     p->toks[paren_end(p, j + 1) + 1].kind == TOK_STRING))) {
            // a macro: NAME, or NAME( ... ) like STR(x)
            if (is_punct(&p->toks[j + 1], "(")) {
                size_t close = paren_end(p, j + 1);
                // only if a string follows, or one came before
                if (!strings && p->toks[close + 1].kind != TOK_STRING) break;
                last = close;
                j = close + 1;
            } else {
                last = j++;
            }
        } else {
            break;
        }
    }
    return strings ? last : NO_TOKEN;
}
#line 345 "src/expr.c-l"
// A single value: name, number, "string", 'c', ( expr ), ({ block }),
// _Generic(...)
static node_t *parse_primary(parser_t *p, size_t *pos) {
    size_t i = *pos;
    const token_t *t = &p->toks[i];

    if (t->kind == TOK_NAME) {
        if (tok_is(t, "_Generic")) return parse_generic(p, pos);
        size_t run = string_run(p, i);               // PREFIX "x"
        if (run != NO_TOKEN) {
            *pos = run + 1;
            return new_node(NODE_STRING, i, run);
        }
        *pos = i + 1;
        return new_node(NODE_NAME, i, i);
    }
    if (t->kind == TOK_NUMBER || t->kind == TOK_CHAR) {
        *pos = i + 1;
        return new_node(t->kind == TOK_NUMBER ? NODE_NUMBER : NODE_CHAR, i, i);
    }
    if (t->kind == TOK_STRING) {
        size_t j = string_run(p, i);                 // "a" "b", "x=" FMT
        *pos = j + 1;
        return new_node(NODE_STRING, i, j);
    }
    if (is_punct(t, "(")) {
        size_t close = match_group(p, i);
        if (close == NO_TOKEN) return NULL;

        if (is_punct(&p->toks[i + 1], "{")) {
            // ({ statements })  GNU C statement expression
            size_t j = i + 1;
            node_t *block = parse_block(p, &j);
            if (!block) return NULL;
            if (!expect(p, j, ")")) {
                node_free(block);
                return NULL;
            }
            node_t *n = new_node(NODE_STMT_EXPR, i, j);
            add_kid(n, block);
            *pos = j + 1;
            return n;
        }

        size_t j = i + 1;
        node_t *inner = parse_binary(p, &j, PREC_COMMA);
        if (!inner) return NULL;
        if (j != close) {
            error_in_expr(p, j, "expected ')' before ");
            node_free(inner);
            return NULL;
        }
        node_t *n = new_node(NODE_PAREN, i, close);
        add_kid(n, inner);
        *pos = close + 1;
        return n;
    }

    error_in_expr(p, i, "expected a value before ");
    return NULL;
}
#line 407 "src/expr.c-l"
// Is there a .. directly inside the [ ] at open? (a[2..5], a[..n])
static int slice_ahead(parser_t *p, size_t open) {
    int depth = 0;
    for (size_t i = open; p->toks[i].kind != TOK_EOF; i++) {
        const token_t *t = &p->toks[i];
        if (is_punct(t, "(") || is_punct(t, "[") || is_punct(t, "{")) depth++;
        if (is_punct(t, ")") || is_punct(t, "]") || is_punct(t, "}")) {
            if (--depth == 0) return 0;
        }
        if (depth == 1 && is_punct(t, "..")) return 1;
    }
    return 0;
}
#line 421 "src/expr.c-l"
// a[lo..hi] at the [ (*pos), a is n: lo and hi can be left out (a[2..],
// a[..n]), not both.
static node_t *parse_slice(parser_t *p, size_t *pos, node_t *n) {
    size_t open = *pos, j = open + 1;
    node_t *lo = NULL, *hi = NULL;
    if (!is_punct(&p->toks[j], "..")) {
        lo = parse_binary(p, &j, PREC_COMMA);
        if (!lo) return NULL;
    }
    if (!expect(p, j, "..")) {
        node_free(lo);
        return NULL;
    }
    size_t dots = j++;
    if (!is_punct(&p->toks[j], "]")) {
        hi = parse_binary(p, &j, PREC_COMMA);
        if (!hi) {
            node_free(lo);
            return NULL;
        }
    } else if (!lo) {
        error_in_expr(p, dots, "write where it starts, like a[0..] for all "
                      "of a, not ");
        return NULL;
    }
    if (!expect(p, j, "]")) {
        node_free(lo);
        node_free(hi);
        return NULL;
    }
    node_t *s = new_node(NODE_SLICE, n->first, j);
    s->name = open;
    s->op = dots;
    add_kid(s, n);
    if (lo) add_kid(s, lo);
    if (hi) add_kid(s, hi);
    *pos = j + 1;
    return s;
}
#line 461 "src/expr.c-l"
// After a value: f(args)  a[i]  a.x  a->x  a++  a--
static node_t *parse_postfix(parser_t *p, size_t *pos, node_t *n) {
    for (;;) {
        size_t i = *pos;
        const token_t *t = &p->toks[i];
        node_t *outer;

        if (is_punct(t, "[") && slice_ahead(p, i)) {        // a[2..5]
            outer = parse_slice(p, pos, n);
            if (!outer) goto fail;

        } else if (is_punct(t, "[")) {
            size_t j = i + 1;
            node_t *index = parse_binary(p, &j, PREC_COMMA);
            if (!index) goto fail;
            if (!expect(p, j, "]")) {
                node_free(index);
                goto fail;
            }
            outer = new_node(NODE_INDEX, n->first, j);
            add_kid(outer, n);
            add_kid(outer, index);
            *pos = j + 1;

        } else if (is_punct(t, "(")) {
            outer = new_node(NODE_CALL, n->first, i);
            add_kid(outer, n);
            n = outer;   // so "fail" frees the call and everything in it
            size_t j = i + 1;

            skip_lines(p, &j);
            while (!is_punct(&p->toks[j], ")")) {
                node_t *arg;
                if (arg_is_type(p, j)) {
                    size_t stop = find_stop(p, j, ",", ")");
                    if (stop == NO_TOKEN) goto fail;
                    arg = new_node(NODE_TYPE, j, stop - 1);
                    j = stop;
                } else if (block_arg(p, j)) {
                    // EACH(n, i, { sum += i; }): a macro given a block
                    arg = parse_block(p, &j);
                    if (!arg) goto fail;
                } else {
                    arg = parse_binary(p, &j, PREC_ASSIGN);
                    if (!arg) goto fail;
                }
                add_kid(outer, arg);

                int other = skip_lines(p, &j);  // #ifdef around an argument
                if (is_punct(&p->toks[j], ")")) break;
                if (other && !is_punct(&p->toks[j], ",")) continue;
                if (!expect(p, j, ",")) goto fail;
                j++;
                skip_lines(p, &j);
                if (is_punct(&p->toks[j], ")")) {       // f(a, )
                    error_tok(p, j, "expected a value before ", "");
                    goto fail;
                }
            }
            outer->last = j;
            *pos = j + 1;

        } else if (is_punct(t, ".") || is_punct(t, "->")) {
            if (p->toks[i + 1].kind != TOK_NAME) {
                error_tok(p, i + 1, "expected a member name before ", "");
                goto fail;
            }
            outer = new_node(NODE_MEMBER, n->first, i + 1);
            outer->op = i;
            outer->name = i + 1;
            add_kid(outer, n);
            *pos = i + 2;

        } else if (is_punct(t, "++") || is_punct(t, "--")) {
            outer = new_node(NODE_POSTFIX, n->first, i);
            outer->op = i;
            add_kid(outer, n);
            *pos = i + 1;

        } else {
            return n;
        }

        n = outer;
    }

fail:
    node_free(n);
    return NULL;
}
#line 552 "src/expr.c-l"
// Prefix operators, sizeof, casts, then a value with its postfix parts.
// [int]max  or  [int, char *]pair: picks a version of a generic. In C
// an expression never starts with [, so this can't mean anything else.
static node_t *parse_instance(parser_t *p, size_t *pos) {
    size_t open = *pos;
    size_t close = match_group(p, open);
    if (close == NO_TOKEN) return NULL;
    if (p->toks[close + 1].kind != TOK_NAME) {
        error_tok(p, close + 1, "expected a generic's name after [ ], found ", "");
        return NULL;
    }
    node_t *n = new_node(NODE_INSTANCE, open, close + 1);
    n->name = close + 1;
    size_t i = open + 1;
    while (i < close) {
        size_t stop = find_stop(p, i, ",", "]");
        if (stop == NO_TOKEN) goto fail;
        if (stop == i) {
            error_tok(p, i, "expected a type before ", "");
            goto fail;
        }
        add_kid(n, new_node(NODE_TYPE, i, stop - 1));
        i = stop;
        if (i < close) i++;                          // the ,
    }
    if (n->kid_count == 0) {
        error_at(p, close, "expected a type in [ ]");
        goto fail;
    }
    *pos = close + 2;
    return n;

fail:
    node_free(n);
    return NULL;
}
#line 589 "src/expr.c-l"
static node_t *parse_unary(parser_t *p, size_t *pos) {
    size_t i = *pos;
    const token_t *t = &p->toks[i];

    if (is_punct(t, "[")) {
        node_t *inst = parse_instance(p, pos);
        if (!inst) return NULL;
        return parse_postfix(p, pos, inst);
    }

    if (is_prefix_op(t)) {
        *pos = i + 1;
        node_t *operand = parse_unary(p, pos);
        if (!operand) return NULL;
        node_t *n = new_node(NODE_UNARY, i, operand->last);
        n->op = i;
        add_kid(n, operand);
        return n;
    }

    if (is_name(t, "sizeof") || is_name(t, "_Alignof") ||
        is_name(t, "alignof") || is_name(t, "__alignof__")) {
        node_t *n = new_node(NODE_SIZEOF, i, i);
        n->op = i;
        size_t j = i + 1;

        if (is_punct(&p->toks[j], "(") && starts_type(p, j + 1)) {
            size_t close = match_group(p, j);   // sizeof(int)
            if (close == NO_TOKEN) {
                node_free(n);
                return NULL;
            }
            add_kid(n, new_node(NODE_TYPE, j + 1, close - 1));
            n->last = close;
            *pos = close + 1;
        } else {
            node_t *operand = parse_unary(p, &j);   // sizeof x, sizeof(x)
            if (!operand) {
                node_free(n);
                return NULL;
            }
            add_kid(n, operand);
            n->last = operand->last;
            *pos = j;
        }
        return n;
    }

    if (is_name(t, "__extension__")) {   // GNU: just a marker, skip it
        *pos = i + 1;
        return parse_unary(p, pos);
    }

    if (is_punct(t, "(") && !is_punct(&p->toks[i + 1], "{")) {
        size_t close = match_group(p, i);
        if (close == NO_TOKEN) return NULL;

        if (is_cast(p, i, close)) {
            node_t *type = new_node(NODE_TYPE, i + 1, close - 1);
            size_t j = close + 1;

            if (is_punct(&p->toks[j], "{")) {
                // (type){ ... }  compound literal; can have a.x after it
                node_t *list = parse_init_list(p, &j);
                if (!list) {
                    node_free(type);
                    return NULL;
                }
                node_t *n = new_node(NODE_COMPOUND, i, list->last);
                add_kid(n, type);
                add_kid(n, list);
                *pos = j;
                return parse_postfix(p, pos, n);
            }

            node_t *operand = parse_unary(p, &j);
            if (!operand) {
                node_free(type);
                return NULL;
            }
            node_t *n = new_node(NODE_CAST, i, operand->last);
            add_kid(n, type);
            add_kid(n, operand);
            *pos = j;
            return n;
        }
    }

    node_t *n = parse_primary(p, pos);
    if (!n) return NULL;
    return parse_postfix(p, pos, n);
}
#line 682 "src/expr.c-l"
// Operators between two values, with precedence (see the table on top).
// Only operators with precedence >= min_prec are taken.
static node_t *parse_binary(parser_t *p, size_t *pos, int min_prec) {
    node_t *left = parse_unary(p, pos);
    if (!left) return NULL;

    for (;;) {
        size_t op = *pos;
        int prec = binary_prec(&p->toks[op]);
        if (prec == PREC_NONE || prec < min_prec) break;
        *pos = op + 1;

        node_t *n;
        if (prec == PREC_TERNARY) {
            // a ? b : c   (c can be another ?: , so right to left)
            node_t *middle = parse_binary(p, pos, PREC_COMMA);
            if (!middle) goto fail;
            if (!expect(p, *pos, ":")) {
                node_free(middle);
                goto fail;
            }
            *pos += 1;
            node_t *right = parse_binary(p, pos, PREC_TERNARY);
            if (!right) {
                node_free(middle);
                goto fail;
            }
            n = new_node(NODE_TERNARY, left->first, right->last);
            n->op = op;
            add_kid(n, left);
            add_kid(n, middle);
            add_kid(n, right);
        } else {
            // a = b = c is a = (b = c): assignment goes right to left.
            // Everything else goes left to right: a - b - c is (a - b) - c.
            int next = prec == PREC_ASSIGN ? PREC_ASSIGN : prec + 1;
            node_t *right = parse_binary(p, pos, next);
            if (!right) goto fail;
            n = new_node(NODE_BINARY, left->first, right->last);
            n->op = op;
            add_kid(n, left);
            add_kid(n, right);
        }
        left = n;
    }
    return left;

fail:
    node_free(left);
    return NULL;
}
#line 734 "src/expr.c-l"
// Parses from first and checks that it ends exactly after last.
static node_t *parse_range(parser_t *p, size_t first, size_t last, int init) {
    size_t pos = first;
    node_t *n = init ? parse_initializer(p, &pos)
                     : parse_binary(p, &pos, PREC_COMMA);
    if (!n) return NULL;
    if (pos != last + 1) {
        const token_t *t = &p->toks[pos];
        if (t->kind != TOK_DIRECTIVE && pos > first &&
            t->line > p->toks[pos - 1].line) {
            // the word is on the next line: most likely a missing ;
            char after[64];
            snprintf(after, sizeof after, " (is a ';' missing at the end of "
                     "line %u?)", p->toks[pos - 1].line);
            error_tok(p, pos, "unexpected ", after);
        } else {
            error_in_expr(p, pos, "unexpected ");
        }
        node_free(n);
        return NULL;
    }
    return n;
}
#line 758 "src/expr.c-l"
node_t *parse_expr_range(parser_t *p, size_t first, size_t last) {
    return parse_range(p, first, last, 0);
}
#line 762 "src/expr.c-l"
node_t *parse_init_range(parser_t *p, size_t first, size_t last) {
    return parse_range(p, first, last, 1);
}
#line 766 "src/expr.c-l"
node_t *parse_call_only(parser_t *p, size_t first, size_t last) {
    size_t pos = first;
    node_t *n = parse_unary(p, &pos);
    if (!n) return NULL;
    if (pos != last + 1) {
        error_in_expr(p, pos, "unexpected ");
        node_free(n);
        return NULL;
    }
    return n;
}
