#pragma once

#include <stddef.h>

#include "lexer.h"
#include "util.h"

// Writes the C code for the tokens into out.
//
// The text between two tokens (spaces, comments, line endings) is copied
// from src as-is, so the output looks like the input: same layout, same
// comments, same line numbers.
//
// For now every token is also copied as-is. Features like <<< will
// change how some tokens are written.
void emit_c(const char *src, const token_list_t *tokens, strbuf_t *out);
