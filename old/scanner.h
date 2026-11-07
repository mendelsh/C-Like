#pragma once

#include <stdio.h>
#include <stdbool.h>
#include "str_pool.h"

typedef struct token_t token_t;
typedef struct scanner_t scanner_t;

enum token_type_t {
    TOKEN_EOF = 0,
    TOKEN_RECEIVER_DEF,
    TOKEN_RECEIVER_CALL,
    // ...
};

struct token_t {
    token_type_t type;
    unsigned line;
    char *text;
};

struct scanner_t {
    char prev;
    unsigned pos, line;
    char *source;
};

void scanner_init(scanner_t *scanner, char *source);
token_t scanner_next(scanner_t *s, str_pool_t *pool);

