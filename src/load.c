// realpath() is POSIX, not plain C: ask the system headers for it.
#define _XOPEN_SOURCE 700

#include "load.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "macro.h"
#include "module.h"
#include "tags.h"
#include "types.h"

static char *copy_string(const char *s, size_t n) {
    char *c = malloc(n + 1);
    if (!c) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    memcpy(c, s, n);
    c[n] = '\0';
    return c;
}

const char *file_text(const cl_file_t *f) {
    return f->code.data ? f->code.data : "";
}

cl_file_t *file_read(const char *path) {
    cl_file_t *f = calloc(1, sizeof *f);
    if (!f) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    f->path = copy_string(path, strlen(path));

    size_t len;
    f->source = read_file(path, &len);
    if (!f->source) {
        fprintf(stderr, "clc: cannot read %s\n", path);
        file_free(f);
        return NULL;
    }
    if (!macro_translate(path, f->source, len, &f->code) ||
        !lex(path, file_text(f), f->code.len, &f->tokens)) {
        file_free(f);
        return NULL;
    }
    return f;
}

void file_free(cl_file_t *f) {
    if (!f) return;
    free(f->path);
    free(f->real_path);
    free(f->source);
    strbuf_free(&f->code);
    token_list_free(&f->tokens);
    node_free(f->tree);
    free(f->module);
    free(f->top);
    free(f->top_is_type);
    if (f->replace) {
        for (size_t i = 0; i < f->tokens.count; i++) free(f->replace[i]);
        free(f->replace);
    }
    for (size_t i = 0; i < f->imp_count; i++) free(f->imp_prefixes[i]);
    free(f->imp_prefixes);
    free(f->imp_modules);
    free(f);
}

// "tests/a/main.cl" + "bitset" -> "tests/a/bitset.cl"
static char *import_path(const char *from, const token_t *name) {
    const char *slash = strrchr(from, '/');
    size_t dir_len = slash ? (size_t)(slash - from) + 1 : 0;

    strbuf_t b = {0};
    strbuf_add(&b, from, dir_len);
    strbuf_add(&b, name->start, name->len);
    strbuf_add_str(&b, ".cl");
    return b.data;
}

static void error_at(const cl_file_t *f, const token_t *t, const char *msg) {
    fprintf(stderr, "%s:%u:%u: error: %s\n", f->path, t->line, t->col, msg);
}

static void add_file(cl_file_t ***list, size_t *count, size_t *cap,
                     cl_file_t *f) {
    if (*count == *cap) {
        *cap = *cap ? *cap * 2 : 8;
        cl_file_t **l = realloc(*list, *cap * sizeof *l);
        if (!l) {
            fprintf(stderr, "clc: out of memory\n");
            exit(1);
        }
        *list = l;
    }
    (*list)[(*count)++] = f;
}

// Loads one file and its imports. `from` / `from_tok` is the import line
// that asked for it (NULL for the file given to clc).
// Returns the file, or NULL on error.
static cl_file_t *load(program_t *prog, const char *path,
                       const cl_file_t *from, const token_t *from_tok) {
    char *real = realpath(path, NULL);
    if (!real) {
        if (from) {
            char msg[PATH_MAX + 64];
            snprintf(msg, sizeof msg, "can't find %s", path);
            error_at(from, from_tok, msg);
        } else {
            fprintf(stderr, "clc: cannot read %s\n", path);
        }
        return NULL;
    }

    // Already loaded (or being loaded)?
    for (size_t i = 0; i < prog->count; i++) {
        cl_file_t *f = prog->files[i];
        if (strcmp(f->real_path, real) != 0) continue;
        free(real);
        if (f->done) return f;

        if (f == from) {
            error_at(from, from_tok, "a file can't import itself");
            return NULL;
        }
        char msg[PATH_MAX + 96];
        snprintf(msg, sizeof msg, "import cycle: %s imports this file "
                 "(directly or through other files)", f->path);
        error_at(from, from_tok, msg);
        return NULL;
    }

    cl_file_t *f = file_read(path);
    if (!f) {
        free(real);
        return NULL;
    }
    f->real_path = real;
    add_file(&prog->files, &prog->count, &prog->cap, f);   // freed with prog

    // 1. The imports first: this file needs their names and types.
    import_line_t *imports = NULL;
    size_t import_count = 0;
    find_imports(&f->tokens, &imports, &import_count);

    int ok = 1;
    for (size_t i = 0; ok && i < import_count; i++) {
        const token_t *name = &f->tokens.items[imports[i].name];
        char *p = import_path(f->path, name);
        cl_file_t *m = load(prog, p, f, name - 1);    // - 1: the "import"
        free(p);
        ok = m && add_import(f, m, imports[i]);
    }
    free(imports);

    // 2. bs . set -> one name token, 3. parse (knowing bs.t is a type),
    // 4. module line and renames.
    char **types = NULL;
    size_t type_count = 0;
    if (ok) ok = merge_module_names(f);
    if (ok) {
        import_type_names(f, &types, &type_count);
        f->tree = parse(f->path, &f->tokens, (const char *const *)types,
                        type_count);
        ok = f->tree != NULL;
    }
    if (ok) ok = read_module_line(f);
    if (ok) ok = check_open_imports(f);
    if (ok) module_renames(f);
    if (ok) tag_typedefs(f);            // struct point -> also point
    if (ok && prog->methods) ok = type_rewrites(f);   // b.set(x), a $f b

    for (size_t i = 0; i < type_count; i++) free(types[i]);
    free(types);
    if (!ok) return NULL;

    f->done = 1;
    add_file(&prog->order, &prog->order_count, &prog->order_cap, f);
    return f;
}

int load_program(const char *path, program_t *prog, int methods) {
    prog->methods = methods;
    return load(prog, path, NULL, NULL) != NULL;
}

void program_free(program_t *prog) {
    for (size_t i = 0; i < prog->count; i++) file_free(prog->files[i]);
    free(prog->files);
    free(prog->order);
    prog->files = NULL;
    prog->order = NULL;
    prog->count = 0;
    prog->cap = 0;
    prog->order_count = 0;
    prog->order_cap = 0;
}
