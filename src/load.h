#pragma once

#include <stddef.h>

#include "lexer.h"
#include "parser.h"
#include "util.h"

// Loading .cl files: the file you give clc, and every file it imports.
//
//     import bitset;   reads bitset.cl from the same folder as the file
//                      with the import line.
//
// Each file is loaded once, even if several files import it. A file's
// code goes into the C output after the code of the files it imports,
// so their declarations come first. An import cycle (a imports b, b
// imports a) is an error.

// One .cl file and everything made from it.
typedef struct {
    char *path;          // the path used in messages and #line
    char *real_path;     // full path, to see if two imports are one file
    char *source;        // the file as read
    strbuf_t code;       // after #macro ... #endmacro (see text())
    token_list_t tokens;
    node_t *tree;        // NULL until parsed
    int done;            // 1 once the file and its imports are loaded
} cl_file_t;

// The code the tokens point into (never NULL, "" for an empty file).
const char *file_text(const cl_file_t *f);

// Reads one file: #macro, then the lexer. No parsing, no imports.
// Returns NULL on error (after printing it).
cl_file_t *file_read(const char *path);

void file_free(cl_file_t *f);

typedef struct {
    cl_file_t **files;   // every file, in the order they were started
    size_t count;
    size_t cap;
    cl_file_t **order;   // the order for the C output: each file after
    size_t order_count;  // the files it imports
    size_t order_cap;
} program_t;

// Loads path and everything it imports (and they import ...).
// Returns 1 on success. On error prints "path:line:col: error: ..." and
// returns 0.
int load_program(const char *path, program_t *prog);

void program_free(program_t *prog);
