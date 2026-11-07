#include "parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *path;
    const token_t *toks;
} parser_t;

static node_t *new_node(node_kind_t kind, size_t first, size_t last) {
    node_t *n = calloc(1, sizeof *n);
    if (!n) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    n->kind = kind;
    n->first = first;
    n->last = last;
    n->name = NO_TOKEN;
    return n;
}

static void add_kid(node_t *parent, node_t *kid) {
    if (parent->kid_count == parent->kid_cap) {
        size_t cap = parent->kid_cap ? parent->kid_cap * 2 : 4;
        node_t **kids = realloc(parent->kids, cap * sizeof *kids);
        if (!kids) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        parent->kids = kids;
        parent->kid_cap = cap;
    }
    parent->kids[parent->kid_count++] = kid;
}

static void error_at(const parser_t *p, size_t i, const char *msg) {
    const token_t *t = &p->toks[i];
    fprintf(stderr, "%s:%u:%u: error: %s\n", p->path, t->line, t->col, msg);
}

static int is_punct(const token_t *t, const char *text) {
    return t->kind == TOK_PUNCT && tok_is(t, text);
}

static int is_open(const token_t *t) {
    return is_punct(t, "(") || is_punct(t, "[") || is_punct(t, "{");
}

static int is_close(const token_t *t) {
    return is_punct(t, ")") || is_punct(t, "]") || is_punct(t, "}");
}

static const char *closer_for(const token_t *t) {
    if (is_punct(t, "(")) return ")";
    if (is_punct(t, "[")) return "]";
    return "}";
}

// Finds the token that closes the ( [ or { at index open, skipping
// everything inside. Returns its index, or NO_TOKEN on error.
static size_t match_group(const parser_t *p, size_t open) {
    const char *close = closer_for(&p->toks[open]);
    size_t i = open + 1;

    for (;;) {
        const token_t *t = &p->toks[i];

        if (t->kind == TOK_EOF) {
            char msg[64];
            snprintf(msg, sizeof msg, "this '%.*s' is never closed",
                     (int)p->toks[open].len, p->toks[open].start);
            error_at(p, open, msg);
            return NO_TOKEN;
        }
        if (is_open(t)) {
            i = match_group(p, i);
            if (i == NO_TOKEN) return NO_TOKEN;
            i++;
            continue;
        }
        if (is_close(t)) {
            if (tok_is(t, close)) return i;

            char msg[96];
            snprintf(msg, sizeof msg,
                     "'%.*s' does not match the '%.*s' on line %u",
                     (int)t->len, t->start,
                     (int)p->toks[open].len, p->toks[open].start,
                     p->toks[open].line);
            error_at(p, i, msg);
            return NO_TOKEN;
        }
        i++;
    }
}

// Names that are followed by ( but are not a function name, like
// int f(void) __attribute__((noreturn)) { ... }
static int is_not_func_name(const token_t *t) {
    static const char *names[] = {
        "__attribute__", "__declspec", "__asm__", "__asm", "asm",
        "_Alignas", "alignas", "sizeof", "typeof", "__typeof__",
    };
    for (size_t i = 0; i < sizeof names / sizeof names[0]; i++) {
        if (tok_is(t, names[i])) return 1;
    }
    return 0;
}

// Reads one top-level item: a declaration ending with ";" (skipped), or
// a function definition (added to file). *pos moves past the item.
// Returns 0 on error.
//
// A function definition is: ... name(params) { body }
// so a { right after a ) means a function body. Not when there was an
// "=" before it: int *p = (int[]){1, 2}; is a variable.
static int parse_top_item(const parser_t *p, size_t *pos, node_t *file) {
    size_t i = *pos;
    size_t name = NO_TOKEN;   // the last "name(" seen in this item
    int saw_assign = 0;

    for (;;) {
        const token_t *t = &p->toks[i];

        if (t->kind == TOK_EOF) break;

        if (is_punct(t, ";")) {
            i++;
            break;
        }
        if (is_punct(t, "=")) saw_assign = 1;

        if (is_punct(t, "(") || is_punct(t, "[")) {
            if (is_punct(t, "(") && i > *pos &&
                p->toks[i - 1].kind == TOK_NAME &&
                !is_not_func_name(&p->toks[i - 1])) {
                name = i - 1;
            }
            size_t close = match_group(p, i);
            if (close == NO_TOKEN) return 0;
            i = close + 1;
            continue;
        }

        if (is_punct(t, "{")) {
            size_t close = match_group(p, i);
            if (close == NO_TOKEN) return 0;

            if (!saw_assign && i > *pos && is_punct(&p->toks[i - 1], ")")) {
                node_t *func = new_node(NODE_FUNC, *pos, close);
                func->name = name;
                add_kid(func, new_node(NODE_BLOCK, i, close));
                add_kid(file, func);
                i = close + 1;
                break;
            }

            i = close + 1;   // struct / union / enum body, or { 1, 2 }
            continue;
        }

        if (is_close(t)) {
            char msg[64];
            snprintf(msg, sizeof msg, "unexpected '%.*s'",
                     (int)t->len, t->start);
            error_at(p, i, msg);
            return 0;
        }

        i++;
    }

    *pos = i;
    return 1;
}

node_t *parse(const char *path, const token_list_t *tokens) {
    parser_t p = {path, tokens->items};
    size_t last = tokens->count - 1;   // the EOF token
    node_t *file = new_node(NODE_FILE, 0, last);

    size_t pos = 0;
    while (p.toks[pos].kind != TOK_EOF) {
        if (p.toks[pos].kind == TOK_DIRECTIVE) {
            pos++;
            continue;
        }
        if (!parse_top_item(&p, &pos, file)) {
            node_free(file);
            return NULL;
        }
    }
    return file;
}

void node_free(node_t *n) {
    if (!n) return;
    for (size_t i = 0; i < n->kid_count; i++) node_free(n->kids[i]);
    free(n->kids);
    free(n);
}

static const char *node_kind_name(node_kind_t kind) {
    switch (kind) {
    case NODE_FILE:  return "file";
    case NODE_FUNC:  return "function";
    case NODE_BLOCK: return "block";
    }
    return "?";
}

static void print_node(const node_t *n, const token_list_t *tokens,
                       int depth) {
    const token_t *first = &tokens->items[n->first];
    const token_t *last = &tokens->items[n->last];

    printf("%*s%s", depth * 2, "", node_kind_name(n->kind));
    if (n->name != NO_TOKEN) {
        const token_t *name = &tokens->items[n->name];
        printf(" %.*s", (int)name->len, name->start);
    }
    if (n->kind != NODE_FILE) {
        if (first->line == last->line) {
            printf("  (line %u)", first->line);
        } else {
            printf("  (lines %u-%u)", first->line, last->line);
        }
    }
    printf("\n");

    for (size_t i = 0; i < n->kid_count; i++) {
        print_node(n->kids[i], tokens, depth + 1);
    }
}

void node_print(const node_t *n, const token_list_t *tokens) {
    print_node(n, tokens, 0);
}
