#pragma once

#include <stddef.h>

// Reads a whole file into memory. Returns NULL on error.
// The result ends with '\0'; its length (without the '\0') goes in *len.
char *read_file(const char *path, size_t *len);

// A growable piece of text. Start with: strbuf_t b = {0};
// data always ends with '\0' once something was added.
typedef struct {
    char *data;
    size_t len;
    size_t cap;
} strbuf_t;

void strbuf_add(strbuf_t *b, const char *s, size_t n);
void strbuf_add_str(strbuf_t *b, const char *s);
void strbuf_free(strbuf_t *b);

// Errors: report() prints like fprintf(stderr, ...), except while
// quiet_errors > 0 (clc reading a C header to learn its types: a header
// it can't read is skipped, not an error).
extern int quiet_errors;
void report(const char *fmt, ...);
