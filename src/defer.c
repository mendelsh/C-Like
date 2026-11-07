// defer: the deferred statement is copied to every place where its { }
// block is left, in reverse order (the last defer runs first):
//
//     end of the block     before the }
//     return x;            { T cl_ret = (x); <defers> return cl_ret; }
//                          (cl_ret is really cl_<number>_ret, see names.h)
//     break; continue;     { <defers> break; }
//
// return x evaluates x first, then runs the defers, then returns the
// saved value — so  defer free(p); return p->len;  is fine.
//
// Each copy starts with a #line, so C errors in it point at the defer
// line; a #line after the copies goes back to the right line.
//
// Not supported yet (an error): goto and labels in a function with defer,
// defer not directly inside { }, return / goto / break / continue that
// jump out of the deferred code, and case: after a defer in a switch.

#include "emit_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    SCOPE_BLOCK,       // a { } block; has defers
    SCOPE_LOOP,        // marks a loop: where break / continue stop
    SCOPE_SWITCH,      // marks a switch: where break stops
    SCOPE_DEFER_BODY,  // the deferred code itself: nothing goes past it
} scope_kind_t;

// The blocks we are inside, innermost first (a linked list through
// parent, living on the C stack).
typedef struct scope_t scope_t;
struct scope_t {
    scope_kind_t kind;
    scope_t *parent;
    node_t **defers;   // SCOPE_BLOCK: the defers seen so far, in order
    size_t count;
    size_t cap;
};

static void emit_stmt(emitter_t *e, node_t *n, scope_t *scope);

// ------------------------------------------------------------------
// Checks
// ------------------------------------------------------------------

// goto and labels are not supported together with defer yet.
static void check_no_goto(emitter_t *e, const node_t *n) {
    if (n->kind == NODE_GOTO || n->kind == NODE_LABEL) {
        emit_error(e, n->first, "goto and labels can't be used in a "
                   "function with defer (not supported yet)");
        return;
    }
    for (size_t i = 0; i < n->kid_count; i++) check_no_goto(e, n->kids[i]);
}

// The deferred code must not jump out of itself.
static void check_defer_body(emitter_t *e, const node_t *n, int in_loop,
                             int in_switch) {
    switch (n->kind) {
    case NODE_RETURN:
        emit_error(e, n->first, "return can't be used inside defer");
        return;
    case NODE_BREAK:
        if (!in_loop && !in_switch) {
            emit_error(e, n->first, "break would jump out of the defer");
        }
        return;
    case NODE_CONTINUE:
        if (!in_loop) {
            emit_error(e, n->first, "continue would jump out of the defer");
        }
        return;
    case NODE_WHILE:
    case NODE_DO:
    case NODE_FOR:
        in_loop = 1;
        break;
    case NODE_SWITCH:
        in_switch = 1;
        break;
    default:
        break;
    }
    for (size_t i = 0; i < n->kid_count; i++) {
        check_defer_body(e, n->kids[i], in_loop, in_switch);
    }
}

// ------------------------------------------------------------------
// Small helpers
// ------------------------------------------------------------------

static void add_defer(scope_t *s, node_t *defer) {
    if (s->count == s->cap) {
        s->cap = s->cap ? s->cap * 2 : 4;
        node_t **d = realloc(s->defers, s->cap * sizeof *d);
        if (!d) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        s->defers = d;
    }
    s->defers[s->count++] = defer;
}

// The line the output is on after writing token i (a # line can go over
// several lines).
static unsigned line_after(const emitter_t *e, size_t i) {
    const token_t *t = &e->toks[i];
    unsigned line = t->line;
    for (size_t k = 0; k < t->len; k++) {
        if (t->start[k] == '\n') line++;
    }
    return line;
}

static void add_line_mark(emitter_t *e, unsigned line) {
    char buf[32];
    snprintf(buf, sizeof buf, "\n#line %u \"", line);
    strbuf_add_str(e->out, buf);
    strbuf_add_str(e->out, e->path);
    strbuf_add_str(e->out, "\"\n");
}

static int ends_with_jump(const node_t *n) {
    return n->kind == NODE_RETURN || n->kind == NODE_BREAK ||
           n->kind == NODE_CONTINUE || n->kind == NODE_GOTO;
}

// ------------------------------------------------------------------
// Writing the deferred code
// ------------------------------------------------------------------

// Writes one copy of the deferred statement.
static void emit_copy(emitter_t *e, node_t *defer) {
    node_t *body = defer->kids[0];
    const token_t *first = &e->toks[body->first];

    // #line so errors in the copy point at the defer, and spaces so the
    // column is right too.
    add_line_mark(e, first->line);
    for (unsigned c = 1; c < first->col; c++) strbuf_add_str(e->out, " ");

    const char *saved = e->pos;
    e->pos = first->start;
    scope_t root = {SCOPE_DEFER_BODY, NULL, NULL, 0, 0};
    emit_stmt(e, body, &root);
    copy_tokens(e, body->last + 1, defer->last + 1);   // the ; if any
    e->pos = saved;
}

// Is s where this kind of jump stops? (break: loop or switch,
// continue: loop, return: the function)
typedef enum { JUMP_END_OF_BLOCK, JUMP_BREAK, JUMP_CONTINUE, JUMP_RETURN } jump_t;

static int stops_at(const scope_t *s, jump_t jump) {
    if (s->kind == SCOPE_DEFER_BODY) return 1;
    if (jump == JUMP_BREAK) return s->kind == SCOPE_LOOP || s->kind == SCOPE_SWITCH;
    if (jump == JUMP_CONTINUE) return s->kind == SCOPE_LOOP;
    return 0;
}

// Does this jump leave a block that has defers?
static int has_defers_to_run(const scope_t *s, jump_t jump) {
    if (jump == JUMP_END_OF_BLOCK) return s->count > 0;
    for (; s && !stops_at(s, jump); s = s->parent) {
        if (s->count) return 1;
    }
    return 0;
}

// Writes the copies for a jump, innermost block first, each block's
// defers last-first. Then a #line back to `line`.
static void emit_defers(emitter_t *e, const scope_t *s, jump_t jump,
                        unsigned line) {
    for (; s && !stops_at(s, jump); s = s->parent) {
        for (size_t i = s->count; i > 0; i--) emit_copy(e, s->defers[i - 1]);
        if (jump == JUMP_END_OF_BLOCK) break;
    }
    add_line_mark(e, line);
}

// ------------------------------------------------------------------
// Statements
// ------------------------------------------------------------------

// Writes the function's return type (the tokens before its name, without
// static / inline / extern / attributes) to out.
// Returns 0 if it can't tell, e.g. for int (*f(void))(int).
static int get_return_type(emitter_t *e, strbuf_t *out) {
    node_t *func = e->func;
    if (func->name == NO_TOKEN) return 0;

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
        if (t->kind == TOK_PUNCT && !tok_is(t, "*")) return 0;

        if (out->len) strbuf_add_str(out, " ");
        if (e->replace && e->replace[i]) strbuf_add_str(out, e->replace[i]);
        else strbuf_add(out, t->start, t->len);
    }
    return out->len > 0;
}

// return;   return x;
static void emit_return(emitter_t *e, node_t *n, scope_t *scope) {
    if (!has_defers_to_run(scope, JUMP_RETURN)) {
        emit_node(e, n);
        return;
    }

    node_t *value = n->kid_count ? n->kids[0] : NULL;
    const token_t *semi = &e->toks[n->last];
    unsigned line = line_after(e, n->last);

    copy_to(e, e->toks[n->first].start);   // the text before "return"

    if (!value) {
        strbuf_add_str(e->out, "{");
        emit_defers(e, scope, JUMP_RETURN, line);
        strbuf_add_str(e->out, "return; }");
        e->pos = semi->start + semi->len;
        return;
    }

    strbuf_t type = {0};
    if (!get_return_type(e, &type)) {
        emit_error(e, n->first, "defer: can't tell this function's return "
                   "type, so return with a value isn't supported here");
        strbuf_free(&type);
        return;
    }
    int is_void = strcmp(type.data, "void") == 0;

    // void f(void) { return g(); } is allowed in C: run g() first
    if (is_void) {
        strbuf_add_str(e->out, "{ (");
    } else {
        strbuf_add_str(e->out, "{ ");
        strbuf_add(e->out, type.data, type.len);
        strbuf_add_str(e->out, " ");
        add_internal(e, "ret = (");
    }
    strbuf_free(&type);

    e->pos = e->toks[value->first].start;
    emit_node(e, value);
    skip_spaces_to(e, semi->start);
    strbuf_add_str(e->out, ");");
    e->pos = semi->start + semi->len;

    emit_defers(e, scope, JUMP_RETURN, line);
    if (is_void) {
        strbuf_add_str(e->out, "return; }");
    } else {
        strbuf_add_str(e->out, "return ");
        add_internal(e, "ret; }");
    }
}

// break;  continue;
static void emit_jump(emitter_t *e, node_t *n, scope_t *scope, jump_t jump) {
    if (!has_defers_to_run(scope, jump)) {
        emit_node(e, n);
        return;
    }
    copy_to(e, e->toks[n->first].start);
    strbuf_add_str(e->out, "{");
    emit_defers(e, scope, jump, line_after(e, n->last));
    strbuf_add_str(e->out, jump == JUMP_BREAK ? "break; }" : "continue; }");
    e->pos = e->toks[n->last].start + e->toks[n->last].len;
}

static void emit_block(emitter_t *e, node_t *block, scope_t *parent) {
    scope_t s = {SCOPE_BLOCK, parent, NULL, 0, 0};
    size_t next = block->first;
    node_t *last_stmt = NULL;

    for (size_t i = 0; i < block->kid_count; i++) {
        node_t *kid = block->kids[i];
        copy_tokens(e, next, kid->first);

        if (kid->kind == NODE_DEFER) {
            check_defer_body(e, kid->kids[0], 0, 0);
            add_defer(&s, kid);

            // Remove the defer from here, but keep its line endings so
            // the lines after it keep their numbers.
            const char *end = e->toks[kid->last].start + e->toks[kid->last].len;
            for (const char *c = e->pos; c < end; c++) {
                if (*c == '\n') strbuf_add_str(e->out, "\n");
            }
            e->pos = end;
        } else {
            if (s.count && (kid->kind == NODE_CASE || kid->kind == NODE_DEFAULT)) {
                emit_error(e, kid->first, "case/default after a defer in the "
                           "same block is not supported (put the case's code "
                           "in its own { })");
            }
            emit_stmt(e, kid, &s);
        }

        next = kid->last + 1;
        last_stmt = kid;
    }

    // Everything up to the }, then the defers (unless the block ends with
    // return / break / ..., which already ran them), then the }.
    copy_tokens(e, next, block->last);
    if (has_defers_to_run(&s, JUMP_END_OF_BLOCK) &&
        !(last_stmt && ends_with_jump(last_stmt))) {
        emit_defers(e, &s, JUMP_END_OF_BLOCK, line_after(e, block->last - 1));
    }
    copy_tokens(e, block->last, block->last + 1);

    free(s.defers);
}

// Writes n; kids that are statements go through emit_stmt (inside a
// loop / switch marker if `marker` is not SCOPE_BLOCK), the rest through
// emit_node.
static void emit_with_kids(emitter_t *e, node_t *n, scope_t *scope,
                           int first_stmt_kid, scope_kind_t marker) {
    scope_t m = {marker, scope, NULL, 0, 0};
    scope_t *kid_scope = marker == SCOPE_BLOCK ? scope : &m;
    size_t next = n->first;

    for (size_t i = 0; i < n->kid_count; i++) {
        node_t *kid = n->kids[i];
        copy_tokens(e, next, kid->first);
        if ((int)i >= first_stmt_kid && !(n->kind == NODE_DO && i == 1)) {
            emit_stmt(e, kid, kid_scope);
        } else {
            emit_node(e, kid);
        }
        next = kid->last + 1;
    }
    copy_tokens(e, next, n->last + 1);
}

static void emit_stmt(emitter_t *e, node_t *n, scope_t *scope) {
    switch (n->kind) {
    case NODE_BLOCK:
        emit_block(e, n, scope);
        return;
    case NODE_DEFER:
        emit_error(e, n->first, "defer must be directly inside { } "
                   "(write: if (x) { defer ...; })");
        return;
    case NODE_RETURN:
        emit_return(e, n, scope);
        return;
    case NODE_BREAK:
        emit_jump(e, n, scope, JUMP_BREAK);
        return;
    case NODE_CONTINUE:
        emit_jump(e, n, scope, JUMP_CONTINUE);
        return;
    case NODE_IF:                          // if (c) a else b: a, b
        emit_with_kids(e, n, scope, 1, SCOPE_BLOCK);
        return;
    case NODE_WHILE:                       // while (c) body
        emit_with_kids(e, n, scope, 1, SCOPE_LOOP);
        return;
    case NODE_DO:                          // do body while (c);
        emit_with_kids(e, n, scope, 0, SCOPE_LOOP);
        return;
    case NODE_FOR:                         // for (a; b; c) body
        emit_with_kids(e, n, scope, 3, SCOPE_LOOP);
        return;
    case NODE_SWITCH:                      // switch (x) body
        emit_with_kids(e, n, scope, 1, SCOPE_SWITCH);
        return;
    default:                               // declarations, expressions, ...
        emit_node(e, n);
        return;
    }
}

void emit_func_with_defer(emitter_t *e, node_t *func) {
    node_t *body = func->kids[0];
    check_no_goto(e, body);

    copy_tokens(e, func->first, body->first);
    node_t *outer = e->func;
    e->func = func;
    emit_block(e, body, NULL);
    e->func = outer;
    copy_tokens(e, body->last + 1, func->last + 1);
}
