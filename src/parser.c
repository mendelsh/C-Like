// Functions, declarations and statements. Expressions are in expr.c.

#include "parser_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static node_t *parse_statement(parser_t *p, size_t *pos);

// ------------------------------------------------------------------
// Small helpers (shared with expr.c through parser_internal.h)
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

node_t *new_node(node_kind_t kind, size_t first, size_t last) {
    node_t *n = calloc(1, sizeof *n);
    if (!n) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    n->kind = kind;
    n->first = first;
    n->last = last;
    n->name = NO_TOKEN;
    n->op = NO_TOKEN;
    return n;
}

void add_kid(node_t *parent, node_t *kid) {
    if (parent->kid_count == parent->kid_cap) {
        parent->kids = grow(parent->kids, &parent->kid_cap, sizeof *parent->kids);
    }
    parent->kids[parent->kid_count++] = kid;
}

void error_at(const parser_t *p, size_t i, const char *msg) {
    const token_t *t = &p->toks[i];
    fprintf(stderr, "%s:%u:%u: error: %s\n", p->path, t->line, t->col, msg);
}

void error_tok(const parser_t *p, size_t i, const char *before,
               const char *after) {
    const token_t *t = &p->toks[i];
    char msg[128];
    if (t->kind == TOK_EOF) {
        snprintf(msg, sizeof msg, "%send of file%s", before, after);
    } else {
        snprintf(msg, sizeof msg, "%s'%.*s'%s", before,
                 (int)(t->len > 40 ? 40 : t->len), t->start, after);
    }
    error_at(p, i, msg);
}

int is_punct(const token_t *t, const char *text) {
    return t->kind == TOK_PUNCT && tok_is(t, text);
}

int is_name(const token_t *t, const char *text) {
    return t->kind == TOK_NAME && tok_is(t, text);
}

int is_open(const token_t *t) {
    return is_punct(t, "(") || is_punct(t, "[") || is_punct(t, "{");
}

int is_close(const token_t *t) {
    return is_punct(t, ")") || is_punct(t, "]") || is_punct(t, "}");
}

static const char *closer_for(const token_t *t) {
    if (is_punct(t, "(")) return ")";
    if (is_punct(t, "[")) return "]";
    return "}";
}

static int in_list(const token_t *t, const char *const *list, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (tok_is(t, list[i])) return 1;
    }
    return 0;
}

int expect(const parser_t *p, size_t i, const char *text) {
    if (is_punct(&p->toks[i], text)) return 1;

    char before[32];
    snprintf(before, sizeof before, "expected '%s' before ", text);
    error_tok(p, i, before, "");
    return 0;
}

// ------------------------------------------------------------------
// Brackets
// ------------------------------------------------------------------

size_t match_group(const parser_t *p, size_t open) {
    const char *close = closer_for(&p->toks[open]);
    size_t i = open + 1;

    for (;;) {
        const token_t *t = &p->toks[i];

        if (t->kind == TOK_EOF) {
            error_tok(p, open, "this ", " is never closed");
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

size_t find_stop(const parser_t *p, size_t i, const char *stop1,
                 const char *stop2) {
    for (;;) {
        const token_t *t = &p->toks[i];

        if (t->kind == TOK_EOF) return i;
        if (is_punct(t, stop1) || (stop2 && is_punct(t, stop2))) return i;
        if (is_close(t)) return i;
        if (is_open(t)) {
            i = match_group(p, i);
            if (i == NO_TOKEN) return NO_TOKEN;
        }
        i++;
    }
}

// ------------------------------------------------------------------
// Types and declarations
// ------------------------------------------------------------------

// Words that can start a declaration or a type name.
static const char *decl_words[] = {
    "void", "char", "short", "int", "long", "float", "double", "signed",
    "unsigned", "_Bool", "bool", "_Complex", "_Imaginary", "__int128",
    "struct", "union", "enum", "typedef",
    "const", "volatile", "restrict", "__restrict", "_Atomic",
    "static", "extern", "auto", "register", "inline", "__inline",
    "_Noreturn", "_Thread_local", "thread_local", "constexpr",
    "_Alignas", "alignas", "typeof", "typeof_unqual", "__typeof__",
    "__attribute__", "__declspec", "__extension__",
    "_Static_assert", "static_assert",
};

static int is_typedef_name(const parser_t *p, const token_t *t) {
    for (size_t i = 0; i < p->typedef_count; i++) {
        const token_t *td = &p->toks[p->typedefs[i]];
        if (td->len == t->len && memcmp(td->start, t->start, t->len) == 0) {
            return 1;
        }
    }
    return 0;
}

int starts_type(const parser_t *p, size_t i) {
    const token_t *t = &p->toks[i];
    if (t->kind != TOK_NAME) return 0;
    if (in_list(t, decl_words, sizeof decl_words / sizeof decl_words[0])) {
        return 1;
    }
    return is_typedef_name(p, t);
}

// Does a declaration start at i?
//
// Yes if it starts with a word like int / static / struct, or with a
// typedef name from this file. Type names from #include files (size_t,
// FILE, uint64_t, ...) are not known, so these patterns count too:
//     name name ...      size_t n = 0;
//     name * name ...    FILE *f;    (as a statement, a * b; does nothing)
static int looks_like_decl(const parser_t *p, size_t i) {
    if (starts_type(p, i)) return 1;
    if (p->toks[i].kind != TOK_NAME) return 0;

    size_t j = i + 1;
    if (p->toks[j].kind == TOK_NAME) return 1;
    if (!is_punct(&p->toks[j], "*")) return 0;
    while (is_punct(&p->toks[j], "*")) j++;
    return p->toks[j].kind == TOK_NAME;
}

// Names followed by ( that are not a function name, like
// int f(void) __attribute__((noreturn)) { ... }
static int is_not_func_name(const token_t *t) {
    static const char *names[] = {
        "__attribute__", "__declspec", "__asm__", "__asm", "asm",
        "_Alignas", "alignas", "sizeof", "typeof", "__typeof__",
    };
    return in_list(t, names, sizeof names / sizeof names[0]);
}

static void add_typedef(parser_t *p, size_t name) {
    if (p->typedef_count == p->typedef_cap) {
        p->typedefs = grow(p->typedefs, &p->typedef_cap, sizeof *p->typedefs);
    }
    p->typedefs[p->typedef_count++] = name;
}

// Reads a declaration ending with ";", or (if allow_func) a function
// definition: ... name(params) { body }.
//
// A { right after a ) means a function body — but not after an "=":
// int *p = (int[]){1, 2}; is a variable.
//
// For "typedef", the new type names are remembered, e.g. point_t in
// typedef struct { ... } point_t;  and fn_t in  typedef int (*fn_t)(int);
//
// Not parsed yet: expressions inside enum { }, struct { } and [ ].
static node_t *parse_decl(parser_t *p, size_t *pos, int allow_func) {
    size_t start = *pos;
    size_t i = start;
    node_t *decl = new_node(NODE_DECL, start, start);

    size_t func_name = NO_TOKEN;   // the last "name(" seen
    int saw_assign = 0;
    int is_typedef = 0;
    size_t td_name = NO_TOKEN;     // typedef: the name being declared
    size_t td_paren_name = NO_TOKEN;   // typedef: name inside (*name)

    for (;;) {
        const token_t *t = &p->toks[i];

        if (t->kind == TOK_EOF) {
            decl->last = i > start ? i - 1 : start;
            break;
        }

        if (is_typedef && (is_punct(t, ";") || is_punct(t, ","))) {
            size_t name = td_paren_name != NO_TOKEN ? td_paren_name : td_name;
            if (name != NO_TOKEN) add_typedef(p, name);
            td_name = NO_TOKEN;
            td_paren_name = NO_TOKEN;
        }

        if (is_punct(t, ";")) {
            decl->last = i;
            i++;
            break;
        }

        if (t->kind == TOK_NAME) {
            if (tok_is(t, "typedef")) is_typedef = 1;
            else td_name = i;
            i++;
            continue;
        }

        if (is_punct(t, "=")) {
            // the value runs until the next , or ;
            saw_assign = 1;
            size_t stop = find_stop(p, i + 1, ",", ";");
            if (stop == NO_TOKEN) goto fail;
            if (stop == i + 1) {
                error_tok(p, stop, "expected a value before ", "");
                goto fail;
            }
            node_t *value = parse_init_range(p, i + 1, stop - 1);
            if (!value) goto fail;
            add_kid(decl, value);
            i = stop;
            continue;
        }

        if (is_punct(t, "(") || is_punct(t, "[")) {
            if (is_punct(t, "(") && i > start &&
                p->toks[i - 1].kind == TOK_NAME &&
                !is_not_func_name(&p->toks[i - 1])) {
                func_name = i - 1;
            }
            size_t close = match_group(p, i);
            if (close == NO_TOKEN) goto fail;

            // typedef int (*fn_t)(int);  -> the name is inside ( )
            if (is_typedef && is_punct(t, "(") &&
                is_punct(&p->toks[i + 1], "*")) {
                for (size_t k = i + 1; k < close; k++) {
                    if (p->toks[k].kind == TOK_NAME) td_paren_name = k;
                }
            }
            i = close + 1;
            continue;
        }

        if (is_punct(t, "{")) {
            size_t close = match_group(p, i);
            if (close == NO_TOKEN) goto fail;

            if (allow_func && !saw_assign && i > start &&
                is_punct(&p->toks[i - 1], ")")) {
                node_free(decl);
                node_t *func = new_node(NODE_FUNC, start, close);
                func->name = func_name;
                node_t *body = parse_block(p, &i);
                if (!body) {
                    node_free(func);
                    return NULL;
                }
                add_kid(func, body);
                *pos = i;
                return func;
            }

            i = close + 1;   // struct / union / enum body
            continue;
        }

        if (is_close(t)) {
            if (i == start) error_tok(p, i, "unexpected ", "");
            else error_tok(p, i, "expected ';' before ", "");
            goto fail;
        }

        i++;
    }

    *pos = i;
    return decl;

fail:
    node_free(decl);
    return NULL;
}

// ------------------------------------------------------------------
// Statements
// ------------------------------------------------------------------

// The expression first..last, or an EMPTY node at `at` if there are no
// tokens (first > last), e.g. the missing parts of for (;;).
static node_t *expr_or_empty(parser_t *p, size_t first, size_t last,
                             size_t at) {
    if (first > last) return new_node(NODE_EMPTY, at, at);
    return parse_expr_range(p, first, last);
}

// Reads "( expression )" at *pos, e.g. the condition of if / while.
static node_t *parse_paren_expr(parser_t *p, size_t *pos, const char *what) {
    size_t open = *pos;
    if (!is_punct(&p->toks[open], "(")) {
        char before[48];
        snprintf(before, sizeof before, "expected '(' after %s, found ", what);
        error_tok(p, open, before, "");
        return NULL;
    }
    size_t close = match_group(p, open);
    if (close == NO_TOKEN) return NULL;
    if (close == open + 1) {
        char msg[48];
        snprintf(msg, sizeof msg, "%s needs a value inside ( )", what);
        error_at(p, close, msg);
        return NULL;
    }
    *pos = close + 1;
    return parse_expr_range(p, open + 1, close - 1);
}

// Reads the statement at *pos and adds it to parent. Returns 0 on error.
static int add_statement(parser_t *p, size_t *pos, node_t *parent) {
    node_t *s = parse_statement(p, pos);
    if (!s) return 0;
    add_kid(parent, s);
    if (s->last > parent->last) parent->last = s->last;
    return 1;
}

// Reads ( expression ) at *pos and adds it to parent. Returns 0 on error.
static int add_paren_expr(parser_t *p, size_t *pos, node_t *parent,
                          const char *what) {
    node_t *e = parse_paren_expr(p, pos, what);
    if (!e) return 0;
    add_kid(parent, e);
    return 1;
}

// Parses first..last as an expression and adds it to parent.
// Returns 0 on error.
static int add_expr(parser_t *p, size_t first, size_t last, node_t *parent) {
    node_t *e = parse_expr_range(p, first, last);
    if (!e) return 0;
    add_kid(parent, e);
    return 1;
}

// for ( init ; condition ; step ) body
static node_t *parse_for(parser_t *p, size_t *pos) {
    size_t i = *pos + 1;
    node_t *n = new_node(NODE_FOR, *pos, *pos);

    if (!is_punct(&p->toks[i], "(")) {
        error_tok(p, i, "expected '(' after for, found ", "");
        goto fail;
    }
    size_t close = match_group(p, i);
    if (close == NO_TOKEN) goto fail;
    i++;

    // init: nothing, a declaration, or an expression
    if (is_punct(&p->toks[i], ";")) {
        add_kid(n, new_node(NODE_EMPTY, i, i));
        i++;
    } else if (looks_like_decl(p, i)) {
        node_t *d = parse_decl(p, &i, 0);
        if (!d) goto fail;
        add_kid(n, d);
    } else {
        size_t stop = find_stop(p, i, ";", NULL);
        if (stop == NO_TOKEN || !expect(p, stop, ";")) goto fail;
        if (!add_expr(p, i, stop - 1, n)) goto fail;
        i = stop + 1;
    }

    // condition
    size_t stop = find_stop(p, i, ";", NULL);
    if (stop == NO_TOKEN || !expect(p, stop, ";")) goto fail;
    node_t *cond = expr_or_empty(p, i, stop - 1, stop);
    if (!cond) goto fail;
    add_kid(n, cond);
    i = stop + 1;

    // step: the rest up to )
    stop = find_stop(p, i, ";", NULL);
    if (stop == NO_TOKEN) goto fail;
    if (stop != close) {
        error_at(p, stop, "too many ';' in for ( ; ; )");
        goto fail;
    }
    node_t *step = expr_or_empty(p, i, close - 1, close);
    if (!step) goto fail;
    add_kid(n, step);

    i = close + 1;
    if (!add_statement(p, &i, n)) goto fail;
    *pos = i;
    return n;

fail:
    node_free(n);
    return NULL;
}

// Reads one statement.
static node_t *parse_statement(parser_t *p, size_t *pos) {
    size_t i = *pos;
    const token_t *t = &p->toks[i];
    node_t *n = NULL;

    if (is_punct(t, "{")) return parse_block(p, pos);

    if (is_punct(t, ";")) {
        *pos = i + 1;
        return new_node(NODE_EMPTY, i, i);
    }

    if (is_name(t, "if")) {
        n = new_node(NODE_IF, i, i);
        i++;
        if (!add_paren_expr(p, &i, n, "if")) goto fail;
        if (!add_statement(p, &i, n)) goto fail;
        if (is_name(&p->toks[i], "else")) {
            i++;
            if (!add_statement(p, &i, n)) goto fail;
        }
    } else if (is_name(t, "while") || is_name(t, "switch")) {
        int is_while = is_name(t, "while");
        n = new_node(is_while ? NODE_WHILE : NODE_SWITCH, i, i);
        i++;
        if (!add_paren_expr(p, &i, n, is_while ? "while" : "switch")) goto fail;
        if (!add_statement(p, &i, n)) goto fail;
    } else if (is_name(t, "do")) {
        n = new_node(NODE_DO, i, i);
        i++;
        if (!add_statement(p, &i, n)) goto fail;
        if (!is_name(&p->toks[i], "while")) {
            error_tok(p, i, "expected 'while' after do { }, found ", "");
            goto fail;
        }
        i++;
        if (!add_paren_expr(p, &i, n, "while")) goto fail;
        if (!expect(p, i, ";")) goto fail;
        n->last = i;
        i++;
    } else if (is_name(t, "for")) {
        n = parse_for(p, &i);
        if (!n) return NULL;
    } else if (is_name(t, "case")) {
        size_t stop = find_stop(p, i + 1, ":", NULL);
        if (stop == NO_TOKEN || !expect(p, stop, ":")) return NULL;
        if (stop == i + 1) {
            error_at(p, stop, "case needs a value");
            return NULL;
        }
        n = new_node(NODE_CASE, i, stop);
        if (!add_expr(p, i + 1, stop - 1, n)) goto fail;
        i = stop + 1;
    } else if (is_name(t, "default")) {
        if (!expect(p, i + 1, ":")) return NULL;
        n = new_node(NODE_DEFAULT, i, i + 1);
        i += 2;
    } else if (is_name(t, "return")) {
        size_t stop = find_stop(p, i + 1, ";", NULL);
        if (stop == NO_TOKEN || !expect(p, stop, ";")) return NULL;
        n = new_node(NODE_RETURN, i, stop);
        if (stop > i + 1 && !add_expr(p, i + 1, stop - 1, n)) goto fail;
        i = stop + 1;
    } else if (is_name(t, "break") || is_name(t, "continue")) {
        if (!expect(p, i + 1, ";")) return NULL;
        n = new_node(is_name(t, "break") ? NODE_BREAK : NODE_CONTINUE,
                     i, i + 1);
        i += 2;
    } else if (is_name(t, "goto")) {
        size_t stop = find_stop(p, i + 1, ";", NULL);
        if (stop == NO_TOKEN || !expect(p, stop, ";")) return NULL;
        if (stop == i + 1) {
            error_at(p, stop, "goto needs a label");
            return NULL;
        }
        n = new_node(NODE_GOTO, i, stop);
        if (stop == i + 2 && p->toks[i + 1].kind == TOK_NAME) {
            n->name = i + 1;                                  // goto name;
        } else if (!add_expr(p, i + 1, stop - 1, n)) {        // goto *p;
            goto fail;
        }
        i = stop + 1;
    } else if (is_name(t, "defer")) {
        // defer statement;  — the statement is run when the block ends
        n = new_node(NODE_DEFER, i, i);
        i++;
        if (!add_statement(p, &i, n)) goto fail;
        n->last = i - 1;     // includes the ; of an expression statement
    } else if (is_name(t, "else")) {
        error_at(p, i, "else without if");
        return NULL;
    } else if (t->kind == TOK_NAME && is_punct(&p->toks[i + 1], ":")) {
        n = new_node(NODE_LABEL, i, i + 1);
        n->name = i;
        i += 2;
    } else if (looks_like_decl(p, i)) {
        return parse_decl(p, pos, 0);
    } else {
        // expression statement: everything up to ;
        size_t stop = find_stop(p, i, ";", NULL);
        if (stop == NO_TOKEN) return NULL;
        if (stop == i) {
            error_tok(p, i, "unexpected ", "");
            return NULL;
        }
        if (!expect(p, stop, ";")) return NULL;
        n = parse_expr_range(p, i, stop - 1);
        if (!n) return NULL;
        i = stop + 1;
    }

    *pos = i;
    return n;

fail:
    node_free(n);
    return NULL;
}

node_t *parse_block(parser_t *p, size_t *pos) {
    size_t open = *pos;
    size_t close = match_group(p, open);
    if (close == NO_TOKEN) return NULL;

    node_t *block = new_node(NODE_BLOCK, open, close);
    size_t i = open + 1;

    while (i < close) {
        if (p->toks[i].kind == TOK_DIRECTIVE) {   // # lines are skipped
            i++;
            continue;
        }
        node_t *s = parse_statement(p, &i);
        if (!s) {
            node_free(block);
            return NULL;
        }
        add_kid(block, s);
    }

    *pos = close + 1;
    return block;
}

// ------------------------------------------------------------------
// File
// ------------------------------------------------------------------

// import name;   (only at the top level of a file)
static node_t *parse_import(parser_t *p, size_t *pos) {
    size_t i = *pos;
    if (p->toks[i + 1].kind != TOK_NAME) {
        error_tok(p, i + 1, "expected a module name after import, found ", "");
        return NULL;
    }
    if (!expect(p, i + 2, ";")) return NULL;
    node_t *n = new_node(NODE_IMPORT, i, i + 2);
    n->name = i + 1;
    *pos = i + 3;
    return n;
}

node_t *parse(const char *path, const token_list_t *tokens) {
    parser_t p = {0};
    p.path = path;
    p.toks = tokens->items;

    size_t last = tokens->count - 1;   // the EOF token
    node_t *file = new_node(NODE_FILE, 0, last);

    size_t pos = 0;
    while (p.toks[pos].kind != TOK_EOF) {
        if (p.toks[pos].kind == TOK_DIRECTIVE) {
            pos++;
            continue;
        }
        node_t *item;
        if (is_name(&p.toks[pos], "import")) {
            item = parse_import(&p, &pos);
        } else {
            item = parse_decl(&p, &pos, 1);
        }
        if (!item) {
            node_free(file);
            free(p.typedefs);
            return NULL;
        }
        add_kid(file, item);
    }

    free(p.typedefs);
    return file;
}

void node_free(node_t *n) {
    if (!n) return;
    for (size_t i = 0; i < n->kid_count; i++) node_free(n->kids[i]);
    free(n->kids);
    free(n);
}

// ------------------------------------------------------------------
// Printing (clc -ast)
// ------------------------------------------------------------------

static const char *node_kind_name(node_kind_t kind) {
    switch (kind) {
    case NODE_FILE:         return "file";
    case NODE_FUNC:         return "function";
    case NODE_IMPORT:       return "import";
    case NODE_DECL:         return "decl";
    case NODE_BLOCK:        return "block";
    case NODE_EMPTY:        return "empty";
    case NODE_IF:           return "if";
    case NODE_WHILE:        return "while";
    case NODE_DO:           return "do";
    case NODE_FOR:          return "for";
    case NODE_SWITCH:       return "switch";
    case NODE_CASE:         return "case";
    case NODE_DEFAULT:      return "default";
    case NODE_LABEL:        return "label";
    case NODE_RETURN:       return "return";
    case NODE_BREAK:        return "break";
    case NODE_CONTINUE:     return "continue";
    case NODE_GOTO:         return "goto";
    case NODE_DEFER:        return "defer";
    case NODE_NAME:         return "name";
    case NODE_NUMBER:       return "number";
    case NODE_STRING:       return "string";
    case NODE_CHAR:         return "char";
    case NODE_PAREN:        return "paren";
    case NODE_UNARY:        return "unary";
    case NODE_POSTFIX:      return "postfix";
    case NODE_BINARY:       return "binary";
    case NODE_TERNARY:      return "ternary";
    case NODE_CALL:         return "call";
    case NODE_INDEX:        return "index";
    case NODE_MEMBER:       return "member";
    case NODE_CAST:         return "cast";
    case NODE_SIZEOF:       return "sizeof";
    case NODE_TYPE:         return "type";
    case NODE_COMPOUND:     return "compound-literal";
    case NODE_INIT_LIST:    return "init-list";
    case NODE_DESIGNATED:   return "designated";
    case NODE_STMT_EXPR:    return "statement-expr";
    case NODE_GENERIC:      return "_Generic";
    case NODE_GENERIC_CASE: return "generic-case";
    }
    return "?";
}

static int is_expr_kind(node_kind_t kind) {
    return kind >= NODE_NAME;
}

static void print_token(const token_list_t *tokens, size_t i) {
    const token_t *t = &tokens->items[i];
    printf(" %.*s", (int)t->len, t->start);
}

// Prints the tokens first..last with one space between them, cut off
// with "..." after about 50 characters.
static void print_text(const token_list_t *tokens, size_t first, size_t last) {
    size_t printed = 0;
    printf(" ");
    for (size_t i = first; i <= last; i++) {
        const token_t *t = &tokens->items[i];
        if (printed + t->len > 50) {
            printf(" ...");
            return;
        }
        printf(" %.*s", (int)t->len, t->start);
        printed += t->len + 1;
    }
}

static void print_node(const node_t *n, const token_list_t *tokens,
                       int depth) {
    printf("%*s", depth * 2, "");

    // sizeof / _Alignof: print the word that was used
    if (n->kind == NODE_SIZEOF) {
        printf("%.*s", (int)tokens->items[n->op].len, tokens->items[n->op].start);
    } else {
        printf("%s", node_kind_name(n->kind));
    }

    switch (n->kind) {
    case NODE_UNARY:
    case NODE_POSTFIX:
    case NODE_BINARY:
    case NODE_MEMBER:
        print_token(tokens, n->op);
        break;
    case NODE_DECL:
    case NODE_NAME:
    case NODE_NUMBER:
    case NODE_STRING:
    case NODE_CHAR:
    case NODE_TYPE:
        print_text(tokens, n->first, n->last);
        break;
    case NODE_DESIGNATED:
        print_text(tokens, n->first, n->op - 1);
        break;
    default:
        break;
    }

    if (n->name != NO_TOKEN) print_token(tokens, n->name);

    // Line numbers for statements; expressions are inside one anyway.
    if (n->kind != NODE_FILE && !is_expr_kind(n->kind)) {
        unsigned first = tokens->items[n->first].line;
        unsigned last = tokens->items[n->last].line;
        if (first == last) printf("  (line %u)", first);
        else printf("  (lines %u-%u)", first, last);
    }
    printf("\n");

    for (size_t i = 0; i < n->kid_count; i++) {
        print_node(n->kids[i], tokens, depth + 1);
    }
}

void node_print(const node_t *n, const token_list_t *tokens) {
    print_node(n, tokens, 0);
}
