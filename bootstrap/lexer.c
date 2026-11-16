#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>

#line 1 "src/lexer.c-l"
#include "lexer.h"
#line 2 "src/lexer.c-l"
#include "names.h"
#line 3 "src/lexer.c-l"
#include "util.h"
#line 5 "src/lexer.c-l"
#include <stdio.h>
#line 6 "src/lexer.c-l"
#include <stdlib.h>
#line 7 "src/lexer.c-l"
#include <string.h>

#line 9 "src/lexer.c-l"
typedef struct {
    const char *path;
    const char *src;
    size_t len;
    size_t pos;
    unsigned line;
    unsigned col;
    int at_line_start;   // nothing but spaces/comments so far on this line?
} lexer_t;
#line 30 "src/lexer.c-l"
static int is_name_start(char c);
#line 34 "src/lexer.c-l"
static int is_digit(char c);
#line 38 "src/lexer.c-l"
static int is_name_char(char c);
#line 43 "src/lexer.c-l"
static char peek(const lexer_t *lx, size_t ahead);
#line 49 "src/lexer.c-l"
static void advance(lexer_t *lx);
#line 61 "src/lexer.c-l"
static int line_splice(const lexer_t *lx);
#line 68 "src/lexer.c-l"
static void error_at(const lexer_t *lx, unsigned line, unsigned col,
                     const char *msg);
#line 75 "src/lexer.c-l"
static int skip_space(lexer_t *lx);
#line 113 "src/lexer.c-l"
static int read_quoted(lexer_t *lx, unsigned line, unsigned col);
#line 133 "src/lexer.c-l"
static void read_directive(lexer_t *lx);
#line 164 "src/lexer.c-l"
static void read_number(lexer_t *lx);
#line 180 "src/lexer.c-l"
static void add_token(token_list_t *out, token_t tok);
#line 197 "src/lexer.c-l"
static int cl_directive(const lexer_t *lx);
#line 220 "src/lexer.c-l"
static int read_token(lexer_t *lx, token_t *tok);
#line 320 "src/lexer.c-l"
static int lex_all(lexer_t *lx, token_list_t *out);
#line 337 "src/lexer.c-l"
int lex(const char *path, const char *src, size_t len, token_list_t *out);
#line 342 "src/lexer.c-l"
int lex_line(const char *src, size_t len, token_list_t *out);
#line 350 "src/lexer.c-l"
void macro_note(const char *path, const token_t *t);
#line 356 "src/lexer.c-l"
void token_list_free(token_list_t *list);
#line 363 "src/lexer.c-l"
int tok_is(const token_t *t, const char *text);
#line 368 "src/lexer.c-l"
int tok_is_hash(const token_t *t, const char *word);
#line 376 "src/lexer.c-l"
const char *token_kind_name(token_kind_t kind);
#line 19 "src/lexer.c-l"
// All operators and punctuation, longest first, so "<<<=" wins over "<<<",
// "<<<" over "<<", and "<<" over "<".
static const char *puncts[] = {
    "<<<=", ">>>=",
    "<<<", ">>>", "<<=", ">>=", "...",
    "..", "->", "++", "--", "<<", ">>", "<=", ">=", "==", "!=", "&&", "||",
    "*=", "/=", "%=", "+=", "-=", "&=", "^=", "|=", "##",
    "[", "]", "(", ")", "{", "}", ".", "&", "*", "+", "-", "~", "!",
    "/", "%", "<", ">", "^", "|", "?", ":", ";", "=", ",", "#",
};
#line 30 "src/lexer.c-l"
static int is_name_start(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}
#line 34 "src/lexer.c-l"
static int is_digit(char c) {
    return c >= '0' && c <= '9';
}
#line 38 "src/lexer.c-l"
static int is_name_char(char c) {
    return is_name_start(c) || is_digit(c);
}
#line 42 "src/lexer.c-l"
// The char at pos + ahead, or '\0' past the end.
static char peek(const lexer_t *lx, size_t ahead) {
    size_t i = lx->pos + ahead;
    return i < lx->len ? lx->src[i] : '\0';
}
#line 48 "src/lexer.c-l"
// Moves one char forward, keeping line and col up to date.
static void advance(lexer_t *lx) {
    if (lx->src[lx->pos] == '\n') {
        lx->line++;
        lx->col = 1;
        lx->at_line_start = 1;
    } else {
        lx->col++;
    }
    lx->pos++;
}
#line 60 "src/lexer.c-l"
// Is there a "\" + line ending here? Returns its length (2 or 3), or 0.
static int line_splice(const lexer_t *lx) {
    if (peek(lx, 0) != '\\') return 0;
    if (peek(lx, 1) == '\n') return 2;
    if (peek(lx, 1) == '\r' && peek(lx, 2) == '\n') return 3;
    return 0;
}
#line 68 "src/lexer.c-l"
static void error_at(const lexer_t *lx, unsigned line, unsigned col,
                     const char *msg) {
    report("%s:%u:%u: error: %s\n", lx->path, line, col, msg);
}
#line 73 "src/lexer.c-l"
// Skips spaces, line endings, "\"-line-endings and comments.
// Returns 0 on an unclosed /* comment.
static int skip_space(lexer_t *lx) {
    while (lx->pos < lx->len) {
        char c = peek(lx, 0);
        int splice = line_splice(lx);

        if (c == ' ' || c == '\t' || c == '\r' || c == '\n' ||
            c == '\f' || c == '\v') {
            advance(lx);
        } else if (splice) {
            for (int i = 0; i < splice; i++) advance(lx);
        } else if (c == '/' && peek(lx, 1) == '/') {
            // A // comment ends at the line ending, unless "\" continues it.
            while (lx->pos < lx->len && peek(lx, 0) != '\n') {
                int s = line_splice(lx);
                for (int i = 0; i < (s ? s : 1); i++) advance(lx);
            }
        } else if (c == '/' && peek(lx, 1) == '*') {
            unsigned line = lx->line, col = lx->col;
            advance(lx);
            advance(lx);
            while (lx->pos < lx->len &&
                   !(peek(lx, 0) == '*' && peek(lx, 1) == '/')) {
                advance(lx);
            }
            if (lx->pos >= lx->len) {
                error_at(lx, line, col, "/* comment is never closed");
                return 0;
            }
            advance(lx);
            advance(lx);
        } else {
            break;
        }
    }
    return 1;
}
#line 112 "src/lexer.c-l"
// Reads "..." or '...' starting at the quote. Returns 0 if not closed.
static int read_quoted(lexer_t *lx, unsigned line, unsigned col) {
    char quote = peek(lx, 0);
    advance(lx);

    while (lx->pos < lx->len && peek(lx, 0) != quote) {
        if (peek(lx, 0) == '\n') break;
        if (peek(lx, 0) == '\\' && lx->pos + 1 < lx->len) advance(lx);
        advance(lx);
    }

    if (peek(lx, 0) != quote) {
        error_at(lx, line, col, quote == '"' ? "string is never closed"
                                             : "char literal is never closed");
        return 0;
    }
    advance(lx);
    return 1;
}
#line 132 "src/lexer.c-l"
// Reads a whole # line, including lines joined with "\".
static void read_directive(lexer_t *lx) {
    while (lx->pos < lx->len && peek(lx, 0) != '\n') {
        int splice = line_splice(lx);
        if (splice) {
            for (int i = 0; i < splice; i++) advance(lx);
        } else if (peek(lx, 0) == '/' && peek(lx, 1) == '*') {
            // a /* comment */ may run over several lines
            advance(lx);
            advance(lx);
            while (lx->pos < lx->len &&
                   !(peek(lx, 0) == '*' && peek(lx, 1) == '/')) {
                advance(lx);
            }
            if (lx->pos < lx->len) {
                advance(lx);
                advance(lx);
            }
        } else {
            advance(lx);
        }
    }

    // Don't include a "\r" before the line ending in the token.
    while (lx->pos > 0 && lx->src[lx->pos - 1] == '\r') {
        lx->pos--;
        lx->col--;
    }
}
#line 162 "src/lexer.c-l"
// Reads a number. Like C, this is loose: 0x1F, 1.5e-3, 10ull, 1.0f all
// become one token; the C compiler checks they make sense.
static void read_number(lexer_t *lx) {
    for (;;) {
        char c = peek(lx, 0);
        char n = peek(lx, 1);
        if ((c == 'e' || c == 'E' || c == 'p' || c == 'P') &&
            (n == '+' || n == '-')) {
            advance(lx);
            advance(lx);
        } else if (is_name_char(c) || (c == '.' && n != '.')) {   // a[2..5]
            advance(lx);
        } else {
            break;
        }
    }
}
#line 180 "src/lexer.c-l"
static void add_token(token_list_t *out, token_t tok) {
    if (out->count == out->cap) {
        size_t cap = out->cap ? out->cap * 2 : 256;
        token_t *items = realloc(out->items, cap * sizeof *items);
        if (!items) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        out->items = items;
        out->cap = cap;
    }
    out->items[out->count++] = tok;
}
#line 194 "src/lexer.c-l"
// At a #: is it c-like's own #module x or #import x (a bare name after
// it; #import "x.h" and #import <x.h> are the C compilers' own)?
// 1: yes; 0: no; -1: #module / #import with no name after it (error).
static int cl_directive(const lexer_t *lx) {
    size_t i = 1;
    while (peek(lx, i) == ' ' || peek(lx, i) == '\t') i++;
    const char *words[] = {"module", "import", "generic"};
    for (size_t w = 0; w < 3; w++) {
        size_t n = strlen(words[w]);
        int same = 1;
        for (size_t k = 0; k < n && same; k++) {
            if (peek(lx, i + k) != words[w][k]) same = 0;
        }
        if (!same || is_name_char(peek(lx, i + n))) continue;
        size_t j = i + n;
        while (peek(lx, j) == ' ' || peek(lx, j) == '\t') j++;
        if (is_name_start(peek(lx, j))) return 1;
        if (w == 1 && peek(lx, j) == '(') return 1;   // #import ( ... )
        if (w == 1 && (peek(lx, j) == '"' || peek(lx, j) == '<')) return 0;
        return -1;
    }
    return 0;
}
#line 218 "src/lexer.c-l"
// Reads one token at the current position (spaces already skipped).
// Returns 0 on error.
static int read_token(lexer_t *lx, token_t *tok) {
    char c = peek(lx, 0);
    unsigned line = lx->line, col = lx->col;
    size_t start = lx->pos;

    int cl = c == '#' && lx->at_line_start ? cl_directive(lx) : 0;
    if (cl < 0) {
        error_at(lx, line, col, "expected a name after #module / #import / "
                 "#generic (#import \"x.h\" is C's)");
        return 0;
    }
    if (cl > 0) {
        // #module x / #import x: the word is one name token ("#import");
        // the rest of the line is read as normal tokens
        advance(lx);
        while (peek(lx, 0) == ' ' || peek(lx, 0) == '\t') advance(lx);
        while (is_name_char(peek(lx, 0))) advance(lx);
        tok->kind = TOK_NAME;

    } else if (c == '#' && lx->at_line_start) {
        tok->kind = TOK_DIRECTIVE;
        read_directive(lx);

    } else if (is_name_start(c)) {
        while (is_name_char(peek(lx, 0))) advance(lx);
        tok->kind = TOK_NAME;

        // Names the compiler adds to the C output start with CL_PREFIX;
        // they are not allowed in .c-l code, so they can't collide.
        size_t name_len = lx->pos - start;
        size_t plen = strlen(CL_PREFIX);
        if (name_len >= plen &&
            (memcmp(lx->src + start, CL_PREFIX, plen) == 0 ||
             memcmp(lx->src + start, CL_PREFIX_UPPER, plen) == 0)) {
            error_at(lx, line, col, "names starting with " CL_PREFIX
                     " are reserved for the compiler");
            return 0;
        }

        // String or char with a prefix: L"..", u"..", U"..", u8"..", L'..'
        size_t n = lx->pos - start;
        const char *s = lx->src + start;
        char q = peek(lx, 0);
        int prefix = (n == 1 && (s[0] == 'L' || s[0] == 'u' || s[0] == 'U')) ||
                     (n == 2 && s[0] == 'u' && s[1] == '8');
        if (prefix && (q == '"' || q == '\'')) {
            if (!read_quoted(lx, line, col)) return 0;
            tok->kind = q == '"' ? TOK_STRING : TOK_CHAR;
        }

    } else if (is_digit(c) || (c == '.' && is_digit(peek(lx, 1)))) {
        tok->kind = TOK_NUMBER;
        read_number(lx);

    } else if (c == '"' || c == '\'') {
        if (!read_quoted(lx, line, col)) return 0;
        tok->kind = c == '"' ? TOK_STRING : TOK_CHAR;

    } else if (c == '$') {
        if (!is_name_start(peek(lx, 1))) {
            error_at(lx, line, col, "$ must be followed by a name, like $set");
            return 0;
        }
        advance(lx);
        while (is_name_char(peek(lx, 0))) advance(lx);
        tok->kind = TOK_OPNAME;

    } else {
        size_t count = sizeof puncts / sizeof puncts[0];
        size_t i;
        for (i = 0; i < count; i++) {
            size_t n = strlen(puncts[i]);
            if (lx->len - lx->pos >= n &&
                memcmp(lx->src + lx->pos, puncts[i], n) == 0) {
                for (size_t k = 0; k < n; k++) advance(lx);
                break;
            }
        }
        if (i == count) {
            char msg[64];
            if (c >= 33 && c <= 126) {
                snprintf(msg, sizeof msg, "unexpected character '%c'", c);
            } else {
                snprintf(msg, sizeof msg, "unexpected byte 0x%02X",
                         (unsigned)(unsigned char)c);
            }
            error_at(lx, line, col, msg);
            return 0;
        }
        tok->kind = TOK_PUNCT;
    }

    tok->start = lx->src + start;
    tok->len = lx->pos - start;
    tok->line = line;
    tok->col = col;
    lx->at_line_start = 0;
    return 1;
}
#line 320 "src/lexer.c-l"
static int lex_all(lexer_t *lx, token_list_t *out) {
    for (;;) {
        if (!skip_space(lx)) return 0;

        if (lx->pos >= lx->len) {
            token_t eof = {TOK_EOF, lx->src + lx->pos, 0, lx->line, lx->col, NULL};
            add_token(out, eof);
            return 1;
        }

        token_t tok;
        if (!read_token(lx, &tok)) return 0;
        tok.macro = NULL;
        add_token(out, tok);
    }
}
#line 337 "src/lexer.c-l"
int lex(const char *path, const char *src, size_t len, token_list_t *out) {
    lexer_t lx = {path, src, len, 0, 1, 1, 1};
    return lex_all(&lx, out);
}
#line 342 "src/lexer.c-l"
int lex_line(const char *src, size_t len, token_list_t *out) {
    lexer_t lx = {"", src, len, 0, 1, 1, 0};     // not at a line's start
    quiet_errors++;
    int ok = lex_all(&lx, out);
    quiet_errors--;
    return ok;
}
#line 350 "src/lexer.c-l"
void macro_note(const char *path, const token_t *t) {
    if (!t->macro) return;
    report("%s:%u:%u: note: this code comes from the macro %s, used here\n",
           path, t->line, t->col, t->macro);
}
#line 356 "src/lexer.c-l"
void token_list_free(token_list_t *list) {
    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->cap = 0;
}
#line 363 "src/lexer.c-l"
int tok_is(const token_t *t, const char *text) {
    size_t n = strlen(text);
    return t->len == n && memcmp(t->start, text, n) == 0;
}
#line 368 "src/lexer.c-l"
int tok_is_hash(const token_t *t, const char *word) {
    if (t->kind != TOK_NAME || t->len == 0 || t->start[0] != '#') return 0;
    size_t i = 1;
    while (i < t->len && (t->start[i] == ' ' || t->start[i] == '\t')) i++;
    size_t n = strlen(word);
    return t->len - i == n && memcmp(t->start + i, word, n) == 0;
}
#line 376 "src/lexer.c-l"
const char *token_kind_name(token_kind_t kind) {
    switch (kind) {
    case TOK_EOF:       return "EOF";
    case TOK_NAME:      return "NAME";
    case TOK_NUMBER:    return "NUMBER";
    case TOK_STRING:    return "STRING";
    case TOK_CHAR:      return "CHAR";
    case TOK_PUNCT:     return "PUNCT";
    case TOK_OPNAME:    return "OPNAME";
    case TOK_DIRECTIVE: return "DIRECTIVE";
    }
    return "?";
}
