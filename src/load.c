// realpath() is POSIX, not plain C: ask the system headers for it.
#define _XOPEN_SOURCE 700

#include "load.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "macro.h"
#include "generics.h"
#include "module.h"
#include "platform.h"
#include "sysheaders.h"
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
    free(f->top_is_private);
    strbuf_free(&f->tag_forward);
    if (f->replace) {
        for (size_t i = 0; i < f->tokens.count; i++) free(f->replace[i]);
        free(f->replace);
    }
    for (size_t i = 0; i < f->imp_count; i++) free(f->imp_prefixes[i]);
    free(f->imp_prefixes);
    free(f->imp_modules);
    free(f->headers);
    for (size_t i = 0; i < f->instance_count; i++) {
        for (size_t k = 0; k < f->instances[i].type_count; k++) {
            free(f->instances[i].types[k]);
        }
        free(f->instances[i].types);
        free(f->instances[i].name);
        for (size_t k = 0; k < f->instances[i].map_count; k++) {
            free(f->instances[i].map_text[k]);
        }
        free(f->instances[i].map_tok);
        free(f->instances[i].map_text);
    }
    free(f->instances);
    for (size_t i = 0; i < f->inner_count; i++) {
        for (size_t k = 0; k < f->inner[i].type_count; k++) free(f->inner[i].types[k]);
        free(f->inner[i].types);
    }
    free(f->inner);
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

// ------------------------------------------------------------------
// C headers: #include "x.h"
// ------------------------------------------------------------------

// If directive token t is  #include "x.h"  or  #include <x.h> , copies
// x.h into out and returns '"' or '<'. Returns 0 if it's not an include.
static int include_line(const token_t *t, char *out, size_t size) {
    const char *c = t->start + 1, *end = t->start + t->len;   // after #
    while (c < end && (*c == ' ' || *c == '\t')) c++;
    if (end - c < 7 || memcmp(c, "include", 7) != 0) return 0;
    c += 7;
    while (c < end && (*c == ' ' || *c == '\t')) c++;
    if (c >= end || (*c != '"' && *c != '<')) return 0;
    char open = *c, close = open == '<' ? '>' : '"';
    const char *name = ++c;
    while (c < end && *c != close) c++;
    if (c >= end || (size_t)(c - name) >= size) return 0;
    memcpy(out, name, (size_t)(c - name));
    out[c - name] = '\0';
    return open;
}

// A system header <name>: its text from the C compiler (sysheaders.c),
// read like a header. NULL if not available.
static cl_file_t *load_sys_header(program_t *prog, const char *name) {
    strbuf_t key = {0};                  // its "path": <stdio.h>
    strbuf_add_str(&key, "<");
    strbuf_add_str(&key, name);
    strbuf_add_str(&key, ">");
    for (size_t i = 0; i < prog->count; i++) {
        if (strcmp(prog->files[i]->real_path, key.data) == 0) {
            strbuf_free(&key);
            return prog->files[i];
        }
    }

    size_t len;
    char *text = sys_header_text(name, &len);
    if (!text) {
        strbuf_free(&key);
        return NULL;
    }
    cl_file_t *h = calloc(1, sizeof *h);
    if (!h) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    h->path = copy_string(key.data, key.len);
    h->real_path = key.data;
    h->source = text;
    h->is_header = 1;
    add_file(&prog->files, &prog->count, &prog->cap, h);   // freed with prog

    // It is one whole piece of C (the compiler put all its own includes
    // in), so it needs nothing else. Errors are quiet, as for headers.
    quiet_errors += getenv("CLC_HEADER_ERRORS") ? 0 : 1;
    strbuf_add(&h->code, text, len);
    if (lex(h->path, file_text(h), h->code.len, &h->tokens)) {
        h->tree = parse(h->path, &h->tokens, NULL, 0);
    }
    quiet_errors -= getenv("CLC_HEADER_ERRORS") ? 0 : 1;
    h->done = 1;
    return h;
}

// Adds header h to f's list, if it's not there yet.
static void add_header(cl_file_t *f, cl_file_t *h) {
    if (h == f) return;
    for (size_t i = 0; i < f->header_count; i++) {
        if (f->headers[i] == h) return;
    }
    add_file(&f->headers, &f->header_count, &f->header_cap, h);
}

// The typedef names in f's headers (for the parser).
static void header_type_names(const cl_file_t *f, char ***out, size_t *count) {
    size_t cap = *count;
    for (size_t k = 0; k < f->header_count; k++) {
        const cl_file_t *h = f->headers[k];
        if (!h->tree) continue;
        const token_t *toks = h->tokens.items;
        for (size_t i = 0; i < h->tree->kid_count; i++) {
            const node_t *d = h->tree->kids[i];
            if (d->kind != NODE_DECL) continue;
            int is_typedef = 0;
            for (size_t j = d->first; j <= d->last; j++) {
                if (toks[j].kind == TOK_NAME && tok_is(&toks[j], "typedef")) is_typedef = 1;
            }
            for (size_t n = 0; is_typedef && n < d->name_count; n++) {
                const token_t *t = &toks[d->names[n]];
                if (*count == cap) {
                    cap = cap ? cap * 2 : 8;
                    char **l = realloc(*out, cap * sizeof *l);
                    if (!l) {
                        fprintf(stderr, "clc: out of memory\n");
                        exit(1);
                    }
                    *out = l;
                }
                char *name = malloc(t->len + 1);
                if (!name) {
                    fprintf(stderr, "clc: out of memory\n");
                    exit(1);
                }
                memcpy(name, t->start, t->len);
                name[t->len] = '\0';
                (*out)[(*count)++] = name;
            }
        }
    }
}

static cl_file_t *load_header(program_t *prog, const char *path);

// Reads the headers f includes ("..." ones and what they include, and
// <...> system ones) and lists them in f->headers.
static void load_headers(program_t *prog, cl_file_t *f) {
    for (size_t i = 0; i < f->tokens.count; i++) {
        char name[PATH_MAX];
        const token_t *t = &f->tokens.items[i];
        if (t->kind != TOK_DIRECTIVE) continue;
        int kind = include_line(t, name, sizeof name);
        if (!kind) continue;

        if (kind == '<') {                  // a system header
            cl_file_t *h = load_sys_header(prog, name);
            if (h) add_header(f, h);
            continue;
        }

        // next to the file, like C does first
        const char *slash = strrchr(f->path, '/');
        strbuf_t p = {0};
        if (slash) strbuf_add(&p, f->path, (size_t)(slash - f->path) + 1);
        strbuf_add_str(&p, name);
        cl_file_t *h = load_header(prog, p.data);
        strbuf_free(&p);
        if (!h) continue;          // not next to it: the C compiler may find
                                   // it with -I; clc just learns nothing
        add_header(f, h);
        for (size_t k = 0; k < h->header_count; k++) add_header(f, h->headers[k]);
    }
}

// Reads one header to learn its types. Errors are quiet: a header clc
// can't read is just not used (tree stays NULL).
static cl_file_t *load_header(program_t *prog, const char *path) {
    char *real = realpath(path, NULL);
    if (!real) return NULL;

    // Already read (or being read: a.h -> b.h -> a.h is fine in C with
    // include guards)?
    for (size_t i = 0; i < prog->count; i++) {
        if (strcmp(prog->files[i]->real_path, real) == 0) {
            free(real);
            return prog->files[i];
        }
    }

    int quiet = getenv("CLC_HEADER_ERRORS") ? 0 : 1;   // to debug clc
    quiet_errors += quiet;
    cl_file_t *h = file_read(path);
    quiet_errors -= quiet;
    if (!h) {
        free(real);
        return NULL;
    }
    h->real_path = real;
    h->is_header = 1;
    add_file(&prog->files, &prog->count, &prog->cap, h);   // freed with prog

    load_headers(prog, h);                   // the headers it includes first

    char **types = NULL;
    size_t type_count = 0;
    header_type_names(h, &types, &type_count);
    quiet_errors += quiet;
    h->tree = parse(h->path, &h->tokens, (const char *const *)types, type_count);
    quiet_errors -= quiet;
    for (size_t i = 0; i < type_count; i++) free(types[i]);
    free(types);

    h->done = 1;
    return h;
}

// ------------------------------------------------------------------
// .cl files
// ------------------------------------------------------------------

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

    // 0. Its "..." C headers, only to learn their types.
    load_headers(prog, f);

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
        header_type_names(f, &types, &type_count);
        f->tree = parse(f->path, &f->tokens, (const char *const *)types,
                        type_count);
        ok = f->tree != NULL;
    }
    if (ok) ok = read_module_line(f);
    if (ok) ok = check_open_imports(f);
    if (ok) module_renames(f);
    if (ok) static_blocks(f);           // static { ... }: static in C
    if (ok) tag_typedefs(f);            // struct point -> also point
    if (ok) ok = generic_versions(f);   // [int]max -> max__int
    if (ok && prog->methods) ok = type_rewrites(f);   // b.set(x), a $f b
    if (ok && prog->methods) ok = generic_expand(f);  // generics in generics

    for (size_t i = 0; i < type_count; i++) free(types[i]);
    free(types);
    if (!ok) return NULL;

    f->done = 1;
    add_file(&prog->order, &prog->order_count, &prog->order_cap, f);
    return f;
}

int load_program(const char *path, program_t *prog, int methods) {
    prog->methods = methods;
    // A compiler clc hasn't seen before: expand the standard C headers
    // now, once, so programs don't wait for them later.
    if (platform()->fresh) sys_headers_prefill();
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
