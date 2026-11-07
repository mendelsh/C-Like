#pragma once

#include <stddef.h>

#include "lexer.h"

// The parser turns the token list into a tree of nodes (an "AST"), so
// later steps know what each part of the code is.
//
// It is built up in small steps. Right now it understands functions,
// declarations and statements. Expressions are not looked inside yet:
// an expression is one NODE_EXPR covering its tokens.
//
// The tree only describes the code; the C output is still copied from
// the tokens.

typedef enum {
    NODE_FILE,      // the whole file; kids: functions and declarations
    NODE_FUNC,      // function definition; kid: its body (a block)
    NODE_DECL,      // declaration: int x = 1, y;  kids: the = values
    NODE_EXPR,      // an expression (not looked inside yet)
    NODE_BLOCK,     // { ... }  kids: the statements
    NODE_EMPTY,     // nothing: a lone ";", or a missing part of for (;;)
    NODE_IF,        // kids: condition, then, [else]
    NODE_WHILE,     // kids: condition, body
    NODE_DO,        // kids: body, condition
    NODE_FOR,       // kids: init, condition, step, body
    NODE_SWITCH,    // kids: value, body
    NODE_CASE,      // case X:  kid: X  (the code after it is a sibling)
    NODE_DEFAULT,   // default:
    NODE_LABEL,     // name:
    NODE_RETURN,    // kid: [value]
    NODE_BREAK,
    NODE_CONTINUE,
    NODE_GOTO,      // goto name;  (goto *p; has the expression as kid)
} node_kind_t;

#define NO_TOKEN ((size_t)-1)

typedef struct node_t node_t;
struct node_t {
    node_kind_t kind;
    size_t first;      // index of the node's first token
    size_t last;       // index of the node's last token
    size_t name;       // FUNC, LABEL, GOTO: index of the name token,
                       // or NO_TOKEN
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
