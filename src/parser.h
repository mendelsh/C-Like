#pragma once

#include <stddef.h>

#include "lexer.h"

// The parser turns the token list into a tree of nodes (an "AST"), so
// later steps know what each part of the code is.
//
// It is built up in small steps. Right now it only finds functions and
// their { body } at the top level of the file; everything else is
// skipped (left as plain tokens, copied to the output as-is).

typedef enum {
    NODE_FILE,     // the whole file; kids: the functions
    NODE_FUNC,     // a function definition; kid: its body
    NODE_BLOCK,    // { ... }  (what is inside is not parsed yet)
} node_kind_t;

#define NO_TOKEN ((size_t)-1)

typedef struct node_t node_t;
struct node_t {
    node_kind_t kind;
    size_t first;      // index of the node's first token
    size_t last;       // index of the node's last token
    size_t name;       // NODE_FUNC: index of the name token, or NO_TOKEN
    node_t **kids;
    size_t kid_count;
    size_t kid_cap;
};

// Returns the tree, or NULL on error (after printing
// "path:line:col: error: ...").
node_t *parse(const char *path, const token_list_t *tokens);

void node_free(node_t *n);

// Prints the tree, one node per line, indented (for clc -ast).
void node_print(const node_t *n, const token_list_t *tokens);
