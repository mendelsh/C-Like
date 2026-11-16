#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>

#line 1 "src/util.c-l"
#include "util.h"
#line 3 "src/util.c-l"
#include <stdarg.h>
#line 4 "src/util.c-l"
#include <stdio.h>
#line 5 "src/util.c-l"
#include <stdlib.h>
#line 6 "src/util.c-l"
#include <string.h>

#line 10 "src/util.c-l"
char *read_file(const char *path, size_t *len);
#line 40 "src/util.c-l"
void strbuf_add(strbuf_t *b, const char *s, size_t n);
#line 59 "src/util.c-l"
void strbuf_add_str(strbuf_t *b, const char *s);
#line 63 "src/util.c-l"
void strbuf_free(strbuf_t *b);
#line 72 "src/util.c-l"
void report(const char *fmt, ...);
#line 70 "src/util.c-l"
int quiet_errors = 0;
#line 8 "src/util.c-l"
// Reads a whole file into memory. Returns NULL on error.
// The result ends with '\0'; its length (without the '\0') goes in *len.
char *read_file(const char *path, size_t *len) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size < 0) {
        fclose(f);
        return NULL;
    }

    char *data = malloc((size_t)size + 1);
    if (!data) {
        fclose(f);
        return NULL;
    }

    size_t got = fread(data, 1, (size_t)size, f);
    fclose(f);
    if (got != (size_t)size) {
        free(data);
        return NULL;
    }

    data[size] = '\0';
    *len = (size_t)size;
    return data;
}
#line 40 "src/util.c-l"
void strbuf_add(strbuf_t *b, const char *s, size_t n) {
    if (b->len + n + 1 > b->cap) {
        size_t cap = b->cap ? b->cap * 2 : 256;
        while (cap < b->len + n + 1) cap *= 2;

        char *data = realloc(b->data, cap);
        if (!data) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        b->data = data;
        b->cap = cap;
    }

    memcpy(b->data + b->len, s, n);
    b->len += n;
    b->data[b->len] = '\0';
}
#line 59 "src/util.c-l"
void strbuf_add_str(strbuf_t *b, const char *s) {
    strbuf_add(b, s, strlen(s));
}
#line 63 "src/util.c-l"
void strbuf_free(strbuf_t *b) {
    free(b->data);
    b->data = NULL;
    b->len = 0;
    b->cap = 0;
}
#line 72 "src/util.c-l"
void report(const char *fmt, ...) {
    if (quiet_errors > 0) return;
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
}
