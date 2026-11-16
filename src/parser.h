#pragma once

#include <stddef.h>

#include "lexer.h"

// The parser turns the token list into a tree of nodes (an "AST"), so
// later steps know what each part of the code is.
//
// It understands functions, declarations, statements and expressions.
// The tree only describes the code; the C output is still copied from
// the tokens. Every node knows its first and last token, so a later
// step can replace exactly the tokens of one node (e.g. a <<< b).
//
// Files: parser.c   functions, declarations, statements
//        expr.c     expressions
//        parser_internal.h   what those two share

typedef enum {
    // --- top level and statements (parser.c) ---
    NODE_FILE,      // the whole file; kids: functions and declarations
    NODE_FUNC,      // function definition; kid: its body (a block)
    NODE_IMPORT,    // #import name  #import name as alias
                    // (name: the module name, names[0]: the alias)
    NODE_MODULE,    // #module name  (first line of a module file)
    NODE_GENERIC_DEF, // [T] T max(T a, T b) { ... }  kid: the function;
                    // names: the type parameters (T)
                    // (also made for the items of a #generic module:
                    // module_generic is 1 then, there is no [ ])
    NODE_GENERIC_LINE, // #generic Type, ...  names: the type names
    NODE_STATIC_MARK, // "static {" or its "}" (or "};"): the items between them are
                    // top-level items with static_block set. Or just
                    // "static" before a #define (#macro): that macro is
                    // private
    NODE_DECL,      // declaration: int x = 1, y;  kids: the = values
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
    NODE_RETURN,    // kid: [value]  (return { ... }: an INIT_LIST)
    NODE_BREAK,
    NODE_CONTINUE,
    NODE_GOTO,      // goto name;  (goto *p; has the expression as kid)
    NODE_DEFER,     // defer statement;  kid: the statement (runs later)

    // --- expressions (expr.c) ---
    NODE_NAME,      // x
    NODE_NUMBER,    // 42
    NODE_STRING,    // "a" "b"  (strings next to each other are one node)
    NODE_CHAR,      // 'a'
    NODE_PAREN,     // ( x )  kid: x
    NODE_UNARY,     // op x   (- ! ~ * & ++ -- $name)  kid: x
    NODE_POSTFIX,   // x op   (++ --)  kid: x
    NODE_BINARY,    // a op b (+ = , <<< $name ...)  kids: a, b
    NODE_TERNARY,   // a ? b : c  kids: a, b, c
    NODE_CALL,      // f(a, b)  kids: f, a, b
    NODE_INDEX,     // a[i]  kids: a, i
    NODE_SLICE,     // a[lo..hi]  kids: a, lo (if written), hi (if written);
                    // name: the [, op: the ..
    NODE_MEMBER,    // a.x  a->x  kid: a; name: x
    NODE_CAST,      // (type) x  kids: type, x
    NODE_SIZEOF,    // sizeof x  sizeof(type)  _Alignof(type)  kid: x or type
    NODE_TYPE,      // a type name, e.g. in a cast (not looked inside)
    NODE_COMPOUND,  // (type){ ... }  kids: type, init list
    NODE_INIT_LIST, // { a, .x = b, [2] = c }  kids: the items
    NODE_DESIGNATED,// .x = b  or  [2] = b  kid: b
    NODE_STMT_EXPR, // ({ ... })  (GNU C)  kid: the block
    NODE_GENERIC,   // _Generic(x, int: a, default: b)  kids: x, cases
    NODE_GENERIC_CASE, // int: a  kids: type, a  (default: a  kid: a)
    NODE_INSTANCE,  // [int]max: picks a version of generic max
                    // kids: the types; name: max
} node_kind_t;

#define NO_TOKEN ((size_t)-1)

// In node_t.flags: the node has c-like types (a slice, a generic struct,
// a generic's T), so it is written from its type trees. On a
// declaration, a function (its head), a type, [int]max. Set by
// generics.c, used by emit.c.
#define NODE_CLIKE 256u

// An expression that is a whole statement (f(x); nothing takes its
// value). Set by the parser.
#define NODE_STATEMENT 512u

typedef struct node_t node_t;
struct node_t {
    node_kind_t kind;
    size_t first;      // index of the node's first token
    size_t last;       // index of the node's last token
    size_t name;       // FUNC, IMPORT, MODULE, LABEL, GOTO, MEMBER: the
                       // name token
    size_t op;         // UNARY, POSTFIX, BINARY, TERNARY, MEMBER, SIZEOF,
                       // DESIGNATED: the operator token
    unsigned flags;    // free for later steps (emit.c uses it); 0 here
    int static_block;  // a top-level item inside  static { ... }
    int module_generic; // GENERIC_DEF: made by #generic (see parser.c)
    size_t *names;     // DECL: the names it declares (int a, *b; -> a, b)
    size_t name_count; // FUNC: its parameters' names
    size_t name_cap;   // (token indices)
    node_t **kids;
    size_t kid_count;
    size_t kid_cap;

    // FUNC, or a DECL of a function: the default values of its parameters
    // (int f(int a, int b = 2)): defaults[i] is parameter i's value (an
    // expression, not a kid), or NULL. defaults is NULL if none has one.
    node_t **defaults;
    size_t param_count;   // how many parameters (... not counted)
    size_t defaults_for;  // DECL: the name token of that function

    // GENERIC_LINE, and the GENERIC_DEFs made from it: per type name
    // (names[k]) its default's tokens, type_default[k] up to
    // type_default_end[k] - 1 (#generic K, Hash = [K]hash.of), or
    // NO_TOKEN. NULL if none has one.
    size_t *type_default;
    size_t *type_default_end;

    // Set by types.c where a struct field may take no room (a pointer to
    // a struct with no fields is left out of its struct, see emit.c): a
    // field read x.f (room_kind ROOM_READ, room: the field's type), x.f =
    // v (ROOM_WRITE, the field's type), a { } list of a struct (ROOM_LIST,
    // the struct's type). Inside a generic it is decided per version.
    const struct type_t *room;
    int room_kind;
};

enum { ROOM_READ = 1, ROOM_WRITE, ROOM_LIST };

// Returns the tree, or NULL on error (after printing
// "path:line:col: error: ...").
// types: extra type names the parser should know, e.g. "bitset.t" from
// an imported module (can be NULL).
node_t *parse(const char *path, const token_list_t *tokens,
              const char *const *types, size_t type_count);

// Is t a word like int, const, struct, static, typedef, __attribute__?
int is_type_word(const token_t *t);

// The name declared in toks[first .. end-1], one part of a declaration
// (between commas), or NO_TOKEN:
//     int x[10]  -> x        struct node *next -> next
//     int (*fp)(int) -> fp   int f(int a)      -> f
//     const t *const p -> p  int a : 3         -> a
size_t declarator_name(const token_t *toks, size_t first, size_t end);

void node_free(node_t *n);

// Prints the tree, one node per line, indented (for clc -ast).
void node_print(const node_t *n, const token_list_t *tokens);
