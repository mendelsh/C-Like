#pragma once

#include <stddef.h>

// The lexer splits source text into tokens: names, numbers, strings,
// operators, ...
//
// Spaces and comments are skipped. Tokens point into the source text
// (they don't copy it), so later steps can copy whatever sits between
// two tokens — spaces, comments — unchanged into the C output.

typedef enum {
    TOK_EOF,        // end of the file (always the last token)
    TOK_NAME,       // foo, int, while  (keywords are names too, for now)
    TOK_NUMBER,     // 42  0x1F  1.5e3  10u
    TOK_STRING,     // "hi"  L"hi"  u8"hi"
    TOK_CHAR,       // 'a'  '\n'
    TOK_PUNCT,      // +  (  {  <<<  >>>=  ...
    TOK_OPNAME,     // $set  (namespace function used as an operator)
    TOK_DIRECTIVE,  // a whole # line, e.g. #include <stdio.h>
} token_kind_t;

typedef struct {
    token_kind_t kind;
    const char *start;   // points into the source text
    size_t len;
    unsigned line;
    unsigned col;
    const char *macro;   // made by this macro's expansion (expand.h): then
                         // line and col are where the macro is used; else
                         // NULL
} token_t;

typedef struct {
    token_t *items;
    size_t count;
    size_t cap;
} token_list_t;

// Splits src into tokens, added to out (start with: token_list_t t = {0};).
// The list always ends with a TOK_EOF token.
// Returns 1 on success. On error prints "path:line:col: error: ..." and
// returns 0.
int lex(const char *path, const char *src, size_t len, token_list_t *out);

// The tokens of one line that is not a # line (a macro's body: a # in it
// is the # operator). No newline in src. Quiet: returns 0 if it can't be
// read.
int lex_line(const char *src, size_t len, token_list_t *out);

// After an error at token t: if a macro's expansion made t, says which
// macro (the error's place is where the macro is used).
void macro_note(const char *path, const token_t *t);

void token_list_free(token_list_t *list);

// Is this token exactly this text? e.g. tok_is(t, "<<<")
int tok_is(const token_t *t, const char *text);

// Is t c-like's #word (#module, #import; "# import" too)? The lexer makes
// these one name token when a bare name follows (#import list), and
// reads the rest of the line as normal tokens.
int tok_is_hash(const token_t *t, const char *word);

// "NAME", "NUMBER", ... for printing.
const char *token_kind_name(token_kind_t kind);
