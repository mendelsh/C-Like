#define _XOPEN_SOURCE 700
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>

#line 1 "src/load.c-l"
// realpath() is POSIX, not plain C: ask the system headers for it.

#line 4 "src/load.c-l"
#include "load.h"
#line 6 "src/load.c-l"
#if defined(_WIN32)
#line 7 "src/load.c-l"
#include <windows.h>
#line 8 "src/load.c-l"
#elif defined(__APPLE__)
#line 9 "src/load.c-l"
#include <mach-o/dyld.h>
#line 10 "src/load.c-l"
#endif
#line 11 "src/load.c-l"
#include <dirent.h>
#line 12 "src/load.c-l"
#include <limits.h>
#line 13 "src/load.c-l"
#include <stdio.h>
#line 14 "src/load.c-l"
#include <stdlib.h>
#line 15 "src/load.c-l"
#include <string.h>
#line 16 "src/load.c-l"
#include <sys/stat.h>
#line 18 "src/load.c-l"
#include "expand.h"
#line 19 "src/load.c-l"
#include "macro.h"
#line 20 "src/load.c-l"
#include "generics.h"
#line 21 "src/load.c-l"
#include "module.h"
#line 22 "src/load.c-l"
#include "platform.h"
#line 23 "src/load.c-l"
#include "sysheaders.h"
#line 24 "src/load.c-l"
#include "tags.h"
#line 25 "src/load.c-l"
#include "types.h"
#line 933 "src/load.c-l"
// Slices: int[..] is [int]slice, a generic struct of this file (not
// written to C itself: only the versions the program uses). With
// -checks the helpers check their bounds.
// T[..] where const T[..] is wanted: the same items, read-only.
#define SLICE_CONST \
    "\n" \
    "[T] [const T]slice slice_const([T]slice s) {\n" \
    "    return ([const T]slice){ s.ptr, s.len };\n" \
    "}\n"

#line 27 "src/load.c-l"
static char *copy_string(const char *s, size_t n);
#line 38 "src/load.c-l"
const char *file_text(const cl_file_t *f);
#line 42 "src/load.c-l"
cl_file_t *file_read(const char *path);
#line 66 "src/load.c-l"
static cl_file_t *file_from_text(const char *path, const char *text);
#line 83 "src/load.c-l"
void file_free(cl_file_t *f);
#line 137 "src/load.c-l"
static void error_at(const cl_file_t *f, const token_t *t, const char *msg);
#line 142 "src/load.c-l"
static void add_file(cl_file_t ***list, size_t *count, size_t *cap,
                     cl_file_t *f);
#line 162 "src/load.c-l"
static int include_line(const token_t *t, char *out, size_t size);
#line 180 "src/load.c-l"
static cl_file_t *load_sys_header(program_t *prog, const char *name);
#line 222 "src/load.c-l"
static void add_header(cl_file_t *f, cl_file_t *h);
#line 231 "src/load.c-l"
static void header_type_names(const cl_file_t *f, char ***out, size_t *count);
#line 268 "src/load.c-l"
static cl_file_t *load_header(program_t *prog, const char *path);
#line 276 "src/load.c-l"
static void load_headers(program_t *prog, cl_file_t *f);
#line 311 "src/load.c-l"
static cl_file_t *load_header(program_t *prog, const char *path);
#line 355 "src/load.c-l"
size_t part_count(const cl_file_t *f);
#line 359 "src/load.c-l"
cl_file_t *part_of(const cl_file_t *f, size_t k);
#line 363 "src/load.c-l"
int same_module(const cl_file_t *a, const cl_file_t *b);
#line 367 "src/load.c-l"
static int is_file(const char *path);
#line 372 "src/load.c-l"
static int is_folder(const char *path);
#line 377 "src/load.c-l"
static int compare_names(const void *a, const void *b);
#line 383 "src/load.c-l"
static char **folder_files(const char *dir, size_t *count);
#line 422 "src/load.c-l"
static cl_file_t *loaded(program_t *prog, const char *real,
                         const cl_file_t *from, const token_t *from_tok,
                         int *err);
#line 451 "src/load.c-l"
static void part_type_names(const cl_file_t *f, char ***out, size_t *count,
                            size_t *cap);
#line 494 "src/load.c-l"
static cl_file_t *load(program_t *prog, const char *path,
                       const cl_file_t *from, const token_t *from_tok,
                       const char *c_module);
#line 497 "src/load.c-l"
static cl_file_t *load_folder(program_t *prog, const char *dir,
                              const cl_file_t *from, const token_t *from_tok,
                              const char *c_module);
#line 503 "src/load.c-l"
static char *dir_of(const char *path);
#line 512 "src/load.c-l"
static char *module_c_id(program_t *prog, const char *found, const char *base,
                         int is_folder, const cl_file_t *f, const token_t *at);
#line 551 "src/load.c-l"
static char *exe_path(void);
#line 579 "src/load.c-l"
static char *find_home(void);
#line 612 "src/load.c-l"
static cl_file_t *load_import(program_t *prog, cl_file_t *f,
                              const token_t *first, const token_t *name);
#line 685 "src/load.c-l"
static int check_c_module(program_t *prog, const cl_file_t *f);
#line 702 "src/load.c-l"
static int import_c(cl_file_t *f, import_line_t line);
#line 721 "src/load.c-l"
static void hide_defaults(cl_file_t *f);
#line 744 "src/load.c-l"
static int load_group(program_t *prog, cl_file_t **files, size_t n);
#line 828 "src/load.c-l"
static cl_file_t *load(program_t *prog, const char *path,
                       const cl_file_t *from, const token_t *from_tok,
                       const char *c_module);
#line 867 "src/load.c-l"
static cl_file_t *load_folder(program_t *prog, const char *dir,
                              const cl_file_t *from, const token_t *from_tok,
                              const char *c_module);
#line 1000 "src/load.c-l"
static int load_group(program_t *prog, cl_file_t **files, size_t n);
#line 1003 "src/load.c-l"
static int load_slices(program_t *prog);
#line 1017 "src/load.c-l"
int load_program(const char *path, program_t *prog, int methods);
#line 1061 "src/load.c-l"
void program_free(program_t *prog);
#line 270 "src/load.c-l"
// Reads the headers f includes ("..." ones and what they include, and
// <...> system ones) and lists them in f->headers.
const char *const cl_builtin_headers[CL_BUILTIN_HEADER_COUNT] = {
    "stdbool.h", "stdint.h", "stddef.h", "stdalign.h",
};
#line 548 "src/load.c-l"
const char *cl_argv0;
#line 930 "src/load.c-l"
cl_file_t *cl_slices;
#line 931 "src/load.c-l"
int cl_checks;
#line 943 "src/load.c-l"
static const char *slice_code =
    "[T] struct slice { T *ptr; size_t len; };\n"
    "\n"
    "[T] [T]slice slice_of(T *p, size_t n, size_t lo, size_t hi) {\n"
    "    if (hi == SIZE_MAX) hi = n;\n"
    "    return ([T]slice){ p + lo, hi - lo };\n"
    "}\n"
    "\n"
    "[T] [T]slice slice_part([T]slice s, size_t lo, size_t hi) {\n"
    "    if (hi == SIZE_MAX) hi = s.len;\n"
    "    return ([T]slice){ s.ptr + lo, hi - lo };\n"
    "}\n"
    "\n" "[T] [const T]slice slice_const([T]slice s) {\n" "    return ([const T]slice){ s.ptr, s.len };\n" "}\n";
#line 957 "src/load.c-l"
static const char *slice_code_checked =
    "[T] struct slice { T *ptr; size_t len; };\n"
    "\n"
    "[T] [T]slice slice_of(T *p, size_t n, size_t lo, size_t hi, const char *file,\n"
    "                      int line) {\n"
    "    if (hi == SIZE_MAX) hi = n;\n"
    "    if (lo > hi || hi > n) {\n"
    "        fflush(stdout);              // what came before, then the error\n"
    "        if (n == SIZE_MAX) {\n"
    "            fprintf(stderr, \"%s:%d: error: slice [%zu..%zu] ends before it starts\\n\",\n"
    "                    file, line, lo, hi);\n"
    "        } else {\n"
    "            fprintf(stderr, \"%s:%d: error: slice [%zu..%zu] does not fit in %zu items\\n\",\n"
    "                    file, line, lo, hi, n);\n"
    "        }\n"
    "        abort();\n"
    "    }\n"
    "    return ([T]slice){ p + lo, hi - lo };\n"
    "}\n"
    "\n"
    "[T] [T]slice slice_part([T]slice s, size_t lo, size_t hi, const char *file,\n"
    "                        int line) {\n"
    "    if (hi == SIZE_MAX) hi = s.len;\n"
    "    if (lo > hi || hi > s.len) {\n"
    "        fflush(stdout);\n"
    "        fprintf(stderr, \"%s:%d: error: slice [%zu..%zu] does not fit in %zu items\\n\",\n"
    "                file, line, lo, hi, s.len);\n"
    "        abort();\n"
    "    }\n"
    "    return ([T]slice){ s.ptr + lo, hi - lo };\n"
    "}\n"
    "\n"
    "[T] T *slice_at([T]slice s, size_t i, const char *file, int line) {\n"
    "    if (i >= s.len) {\n"
    "        fflush(stdout);\n"
    "        fprintf(stderr, \"%s:%d: error: index %zu is outside the slice (%zu items)\\n\",\n"
    "                file, line, i, s.len);\n"
    "        abort();\n"
    "    }\n"
    "    return s.ptr + i;\n"
    "}\n"
    "\n" "[T] [const T]slice slice_const([T]slice s) {\n" "    return ([const T]slice){ s.ptr, s.len };\n" "}\n";
#line 27 "src/load.c-l"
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
#line 38 "src/load.c-l"
const char *file_text(const cl_file_t *f) {
    return f->code.data ? f->code.data : "";
}
#line 42 "src/load.c-l"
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
#line 65 "src/load.c-l"
// A file made from text (clc's own c-like code), named path.
static cl_file_t *file_from_text(const char *path, const char *text) {
    cl_file_t *f = calloc(1, sizeof *f);
    if (!f) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    f->path = copy_string(path, strlen(path));
    f->real_path = copy_string(path, strlen(path));
    f->source = copy_string(text, strlen(text));
    if (!macro_translate(path, f->source, strlen(text), &f->code) ||
        !lex(path, file_text(f), f->code.len, &f->tokens)) {
        file_free(f);
        return NULL;
    }
    return f;
}
#line 83 "src/load.c-l"
void file_free(cl_file_t *f) {
    if (!f) return;
    free(f->path);
    free(f->real_path);
    free(f->source);
    strbuf_free(&f->code);
    token_list_free(&f->tokens);
    node_free(f->tree);
    free(f->module);
    free(f->c_module);
    free(f->top);
    free(f->top_is_type);
    free(f->top_is_private);
    free(f->macros);
    free(f->macro_private);
    free(f->macro_line);
    free(f->hidden);
    if (f->owns_parts) free(f->parts);
    strbuf_free(&f->tag_forward);
    if (f->replace) {
        for (size_t i = 0; i < f->tokens.count; i++) free(f->replace[i]);
        free(f->replace);
    }
    for (size_t i = 0; i < f->imp_count; i++) free(f->imp_prefixes[i]);
    free(f->imp_prefixes);
    free(f->imp_modules);
    free(f->c_prefix);
    free(f->c_global);
    free(f->headers);
    for (size_t i = 0; i < f->instance_count; i++) {
        free(f->instances[i].args);
        free(f->instances[i].name);
        for (size_t k = 0; k < f->instances[i].map_count; k++) {
            free(f->instances[i].map_text[k]);
        }
        free(f->instances[i].map_tok);
        free(f->instances[i].map_text);
    }
    free(f->instances);
    for (size_t i = 0; i < f->inner_text_count; i++) {
        free(f->inner_texts[i].text);
        free(f->inner_texts[i].types);
    }
    free(f->inner_texts);
    free(f->inner_recvs);
    for (size_t i = 0; i < f->inner_count; i++) {
        free(f->inner[i].types);
        free(f->inner[i].open);
        free(f->inner[i].lead);
    }
    free(f->inner);
    free(f);
}
#line 137 "src/load.c-l"
static void error_at(const cl_file_t *f, const token_t *t, const char *msg) {
    fprintf(stderr, "%s:%u:%u: error: %s\n", f->path, t->line, t->col, msg);
    macro_note(f->path, t);
}
#line 142 "src/load.c-l"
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
#line 156 "src/load.c-l"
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
#line 178 "src/load.c-l"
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
#line 221 "src/load.c-l"
// Adds header h to f's list, if it's not there yet.
static void add_header(cl_file_t *f, cl_file_t *h) {
    if (h == f) return;
    for (size_t i = 0; i < f->header_count; i++) {
        if (f->headers[i] == h) return;
    }
    add_file(&f->headers, &f->header_count, &f->header_cap, h);
}
#line 230 "src/load.c-l"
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
#line 276 "src/load.c-l"
static void load_headers(program_t *prog, cl_file_t *f) {
    // a .c-l file always has these (CL_BUILTIN_INCLUDES)
    for (size_t k = 0; !f->is_header && k < CL_BUILTIN_HEADER_COUNT; k++) {
        cl_file_t *h = load_sys_header(prog, cl_builtin_headers[k]);
        if (h) add_header(f, h);
    }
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
#line 309 "src/load.c-l"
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
#line 351 "src/load.c-l"
// ------------------------------------------------------------------
// .c-l files
// ------------------------------------------------------------------

size_t part_count(const cl_file_t *f) {
    return f->part_count ? f->part_count : 1;
}
#line 359 "src/load.c-l"
cl_file_t *part_of(const cl_file_t *f, size_t k) {
    return f->part_count ? f->parts[k] : (cl_file_t *)f;
}
#line 363 "src/load.c-l"
int same_module(const cl_file_t *a, const cl_file_t *b) {
    return a == b || (a->parts && a->parts == b->parts);
}
#line 367 "src/load.c-l"
static int is_file(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}
#line 372 "src/load.c-l"
static int is_folder(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}
#line 377 "src/load.c-l"
static int compare_names(const void *a, const void *b) {
    return strcmp(*(char *const *)a, *(char *const *)b);
}
#line 381 "src/load.c-l"
// The .c-l files in folder dir ("dir/a.c-l", ...), sorted by name. New
// strings in a new array.
static char **folder_files(const char *dir, size_t *count) {
    char **list = NULL;
    size_t cap = 0;
    *count = 0;
    DIR *d = opendir(dir);
    if (!d) return NULL;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        size_t n = strlen(e->d_name);
        if (n <= CL_EXT_LEN || e->d_name[0] == '.' ||
            strcmp(e->d_name + n - CL_EXT_LEN, CL_EXT) != 0) {
            continue;
        }
        strbuf_t b = {0};
        strbuf_add_str(&b, dir);
        strbuf_add_str(&b, "/");
        strbuf_add_str(&b, e->d_name);
        if (!is_file(b.data)) {
            strbuf_free(&b);
            continue;
        }
        if (*count == cap) {
            cap = cap ? cap * 2 : 8;
            char **l = realloc(list, cap * sizeof *l);
            if (!l) {
                fprintf(stderr, "clc: out of memory\n");
                exit(1);
            }
            list = l;
        }
        list[(*count)++] = b.data;
    }
    closedir(d);
    if (*count) qsort(list, *count, sizeof *list, compare_names);
    return list;
}
#line 420 "src/load.c-l"
// Is the file with full path `real` loaded already (or being loaded)?
// Returns it if done; else NULL, with *err set if it is a cycle.
static cl_file_t *loaded(program_t *prog, const char *real,
                         const cl_file_t *from, const token_t *from_tok,
                         int *err) {
    *err = 0;
    for (size_t i = 0; i < prog->count; i++) {
        cl_file_t *f = prog->files[i];
        if (strcmp(f->real_path, real) != 0) continue;
        if (f->done) return f;
        *err = 1;
        if (f == from) {
            error_at(from, from_tok, "a file can't import itself");
            return NULL;
        }
        if (from && same_module(f, from)) {
            error_at(from, from_tok, "a module can't import itself (its "
                     "files see each other's names already)");
            return NULL;
        }
        char msg[PATH_MAX + 96];
        snprintf(msg, sizeof msg, "import cycle: %s imports this file "
                 "(directly or through other files)", f->path);
        error_at(from, from_tok, msg);
        return NULL;
    }
    return NULL;
}
#line 449 "src/load.c-l"
// The typedef names of the other files of f's module ("t", "word"): f
// can use them before they are parsed. Adds new strings to *out.
static void part_type_names(const cl_file_t *f, char ***out, size_t *count,
                            size_t *cap) {
    for (size_t k = 0; k < f->part_count; k++) {
        const cl_file_t *g = f->parts[k];
        if (g == f) continue;
        const token_t *toks = g->tokens.items;
        int depth = 0;
        for (size_t i = 0; i < g->tokens.count && toks[i].kind != TOK_EOF; i++) {
            const token_t *t = &toks[i];
            if (t->kind == TOK_PUNCT && (tok_is(t, "{") || tok_is(t, "(") || tok_is(t, "["))) depth++;
            if (t->kind == TOK_PUNCT && (tok_is(t, "}") || tok_is(t, ")") || tok_is(t, "]"))) depth--;
            if (depth != 0 || t->kind != TOK_NAME || !tok_is(t, "typedef")) continue;
            // typedef ... a, *b;  -> a, b
            size_t part = i + 1;
            int d = 0;
            for (size_t j = i + 1; j < g->tokens.count && toks[j].kind != TOK_EOF; j++) {
                const token_t *u = &toks[j];
                if (u->kind == TOK_PUNCT && (tok_is(u, "{") || tok_is(u, "(") || tok_is(u, "["))) d++;
                if (u->kind == TOK_PUNCT && (tok_is(u, "}") || tok_is(u, ")") || tok_is(u, "]"))) d--;
                if (d != 0 || u->kind != TOK_PUNCT || !(tok_is(u, ",") || tok_is(u, ";"))) continue;
                size_t name = declarator_name(toks, part, j);
                if (name != NO_TOKEN) {
                    if (*count == *cap) {
                        *cap = *cap ? *cap * 2 : 8;
                        char **l = realloc(*out, *cap * sizeof *l);
                        if (!l) {
                            fprintf(stderr, "clc: out of memory\n");
                            exit(1);
                        }
                        *out = l;
                    }
                    (*out)[(*count)++] = copy_string(toks[name].start, toks[name].len);
                }
                part = j + 1;
                if (tok_is(u, ";")) {
                    i = j;
                    break;
                }
            }
        }
    }
}
#line 501 "src/load.c-l"
// #import name  in f: loads name.c-l next to f, or else the folder name/.
// The folder of path ("dir/x.c-l" -> "dir", "x.c-l" -> ""). New string.
static char *dir_of(const char *path) {
    const char *slash = strrchr(path, '/');
    return copy_string(path, slash ? (size_t)(slash - path) : 0);
}
#line 508 "src/load.c-l"
// The C part of names for the module at `found` (a file, or a folder if
// is_folder), found in folder `base`: its path from the project root (or
// from base, outside the project), with _ for /: net/http -> "net_http".
// NULL if a folder name can't be in a C name (after printing why).
static char *module_c_id(program_t *prog, const char *found, const char *base,
                         int is_folder, const cl_file_t *f, const token_t *at) {
    char *real = realpath(found, NULL);
    char *rbase = realpath(*base ? base : ".", NULL);
    const char *rel = NULL;
    size_t n = prog->root_real ? strlen(prog->root_real) : 0;
    if (real && n && strncmp(real, prog->root_real, n) == 0 && real[n] == '/') {
        rel = real + n + 1;                          // in the project
    } else if (real && rbase && strncmp(real, rbase, strlen(rbase)) == 0 &&
               real[strlen(rbase)] == '/') {
        rel = real + strlen(rbase) + 1;              // in a -M folder
    } else if (real) {
        rel = strrchr(real, '/') ? strrchr(real, '/') + 1 : real;
    }
    char *id = rel ? copy_string(rel, strlen(rel)) : NULL;
    free(real);
    free(rbase);
    if (!id) return NULL;
    size_t len = strlen(id);
    if (!is_folder && len > CL_EXT_LEN) id[len - CL_EXT_LEN] = '\0';
    for (char *c = id; *c; c++) {
        if (*c == '/') {
            *c = '_';
        } else if (!((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') ||
                     (*c >= '0' && *c <= '9') || *c == '_')) {
            char msg[PATH_MAX + 128];
            snprintf(msg, sizeof msg, "the path %s can't be part of C names: "
                     "use only letters, digits and _ in its folder names", rel);
            error_at(f, at, msg);
            free(id);
            return NULL;
        }
    }
    return id;
}
#line 550 "src/load.c-l"
// The clc program's full path, or NULL.
static char *exe_path(void) {
#if defined(_WIN32)
    char buf[MAX_PATH];
    DWORD n = GetModuleFileNameA(NULL, buf, sizeof buf);
    if (n > 0 && n < sizeof buf) {
        for (DWORD i = 0; i < n; i++) {
            if (buf[i] == '\\') buf[i] = '/';
        }
        return copy_string(buf, n);
    }
#elif defined(__APPLE__)
    char buf[PATH_MAX];
    uint32_t size = sizeof buf;
    if (_NSGetExecutablePath(buf, &size) == 0) {
        char *r = realpath(buf, NULL);
        if (r) return r;
    }
#elif defined(__linux__)
    char *r = realpath("/proc/self/exe", NULL);
    if (r) return r;
#endif
    if (cl_argv0 && strchr(cl_argv0, '/')) return realpath(cl_argv0, NULL);
    return NULL;
}
#line 576 "src/load.c-l"
// clc's folder with std/ in it: CLC_HOME, else next to the clc program,
// one folder up (build/clc in clc's own folder), or ../lib/clc (an
// installed bin/clc). NULL if none has std/.
static char *find_home(void) {
    const char *env = getenv("CLC_HOME");
    if (env && *env) {
        char *r = realpath(env, NULL);
        return r ? r : copy_string(env, strlen(env));
    }
    char *exe = exe_path();
    if (!exe) return NULL;
    char *dir = dir_of(exe);
    free(exe);
    static const char *const tries[] = {"", "/..", "/../lib/clc"};
    for (size_t k = 0; k < sizeof tries / sizeof tries[0]; k++) {
        strbuf_t b = {0};
        strbuf_add_str(&b, dir);
        strbuf_add_str(&b, tries[k]);
        size_t base_len = b.len;
        strbuf_add_str(&b, "/std");
        if (is_folder(b.data)) {
            b.data[base_len] = '\0';
            char *r = realpath(b.data, NULL);
            strbuf_free(&b);
            free(dir);
            return r;
        }
        strbuf_free(&b);
    }
    free(dir);
    return NULL;
}
#line 609 "src/load.c-l"
// #import path in f (tokens first .. name: net/http): loads path.c-l or
// the folder path/, looking next to f, then in the project root, then in
// each -M folder (and CLC_PATH).
static cl_file_t *load_import(program_t *prog, cl_file_t *f,
                              const token_t *first, const token_t *name) {
    // errors point at "#import", or in #import ( ... ) at the path
    const token_t *at = tok_is_hash(first - 1, "import") ? first - 1 : first;
    strbuf_t rel = {0};                              // net/http
    for (const token_t *t = first; t <= name; t++) strbuf_add(&rel, t->start, t->len);

    char *here = dir_of(f->path);
    // std/...: only clc's own (no project can have another std)
    int is_std = rel.len > 4 && strncmp(rel.data, "std/", 4) == 0;
    if (is_std && !prog->home) {
        error_at(f, at, "can't find clc's std folder: it is looked for next "
                 "to the clc program and one folder up (or set CLC_HOME to "
                 "the folder that has std/ in it)");
        free(here);
        strbuf_free(&rel);
        return NULL;
    }
    size_t base_count = is_std ? 1 : 2 + prog->lib_count;
    for (size_t b = 0; b < base_count; b++) {
        const char *base = is_std ? prog->home : b == 0 ? here : b == 1
                           ? prog->root_dir : prog->lib_dirs[b - 2];
        if (!is_std && b == 1 && strcmp(base, here) == 0) continue;   // the same folder
        strbuf_t p = {0};
        if (*base) {
            strbuf_add_str(&p, base);
            strbuf_add_str(&p, "/");
        }
        strbuf_add(&p, rel.data, rel.len);
        char *folder = copy_string(p.data, p.len);
        strbuf_add_str(&p, CL_EXT);
        int has_file = is_file(p.data), has_folder = is_folder(folder);
        cl_file_t *m = NULL;
        int found = has_file || has_folder;
        if (has_file && has_folder) {
            char msg[2 * PATH_MAX + 64];
            snprintf(msg, sizeof msg, "both %s and the folder %s/ are there; "
                     "keep only one", p.data, folder);
            error_at(f, name, msg);
        } else if (found) {
            char *id = module_c_id(prog, has_file ? p.data : folder, base,
                                   has_folder, f, at);
            if (id) {
                m = has_folder ? load_folder(prog, folder, f, at, id)
                               : load(prog, p.data, f, at, id);
            }
            free(id);
        }
        strbuf_free(&p);
        free(folder);
        if (found) {
            free(here);
            strbuf_free(&rel);
            return m;
        }
    }
    char msg[2 * PATH_MAX + 256];
    if (is_std) {
        snprintf(msg, sizeof msg, "can't find %s: clc's std has no %s%s (in %s)",
                 rel.data, rel.data, CL_EXT, prog->home);
    } else {
        snprintf(msg, sizeof msg, "can't find %s: no %s%s or folder %s/ next to "
                 "this file, in the project root, or in a -M folder", rel.data,
                 rel.data, CL_EXT, rel.data);
    }
    error_at(f, at, msg);
    free(here);
    strbuf_free(&rel);
    return NULL;
}
#line 683 "src/load.c-l"
// Two modules can't have the same C names (cl_module_list_...): a module
// at another path giving the same c_module. Returns 0 (after printing).
static int check_c_module(program_t *prog, const cl_file_t *f) {
    for (size_t i = 0; i < prog->count; i++) {
        const cl_file_t *g = prog->files[i];
        if (g == f || !g->c_module || same_module(g, f) ||
            strcmp(g->c_module, f->c_module) != 0) {
            continue;
        }
        fprintf(stderr, "%s: error: %s and %s both get the C names "
                "cl_module_%s_...; rename one of them\n", f->path, g->path,
                f->path, f->c_module);
        return 0;
    }
    return 1;
}
#line 700 "src/load.c-l"
// #import c (as x): c.free is C's own free, also where a module has a
// free of its own. Not a module: no file, nothing else to load.
static int import_c(cl_file_t *f, import_line_t line) {
    const token_t *alias = line.alias != NO_TOKEN ? &f->tokens.items[line.alias] : NULL;
    if (alias && tok_is(alias, "_")) {
        error_at(f, &f->tokens.items[line.alias], "#import c as _ would change nothing: C's names "
                 "are already there without a prefix (c.x is for when a "
                 "module's own x hides C's)");
        return 0;
    }
    if (f->c_prefix) {
        error_at(f, &f->tokens.items[line.name], "c is imported twice in this file");
        return 0;
    }
    const token_t *t = alias ? alias : &f->tokens.items[line.name];
    f->c_prefix = copy_string(t->start, t->len);
    return 1;
}
#line 719 "src/load.c-l"
// Default values of parameters (int b = 2) are not C: their tokens, from
// the = on, are hidden in the output (calls get the value instead).
static void hide_defaults(cl_file_t *f) {
    for (size_t k = 0; k < f->tree->kid_count; k++) {
        const node_t *n = f->tree->kids[k];
        if (n->kind == NODE_GENERIC_DEF) n = n->kids[0];
        if (!n->defaults) continue;
        if (!f->hidden) {
            f->hidden = calloc(f->tokens.count, 1);
            if (!f->hidden) {
                fprintf(stderr, "clc: out of memory\n");
                exit(1);
            }
        }
        for (size_t i = 0; i < n->param_count; i++) {
            const node_t *d = n->defaults[i];
            if (!d) continue;
            for (size_t t = d->first - 1; t <= d->last; t++) f->hidden[t] = 1;
        }
    }
}
#line 741 "src/load.c-l"
// Loads files (one file, or all files of a folder module) and their
// imports, step by step for all of them together: the files of one
// module see each other's names. Returns 0 on error.
static int load_group(program_t *prog, cl_file_t **files, size_t n) {
    int ok = 1;

    // 0. Their "..." C headers, only to learn their types.
    // 1. The imports first: these files need their names and types.
    for (size_t k = 0; ok && k < n; k++) {
        cl_file_t *f = files[k];
        load_headers(prog, f);
        import_line_t *imports = NULL;
        size_t import_count = 0;
        find_imports(&f->tokens, &imports, &import_count);
        for (size_t i = 0; ok && i < import_count; i++) {
            const token_t *name = &f->tokens.items[imports[i].name];
            const token_t *first = &f->tokens.items[imports[i].first];
            if (first == name && tok_is(name, "c")) {   // #import c: C's names
                ok = import_c(f, imports[i]);
                continue;
            }
            cl_file_t *m = load_import(prog, f, first, name);
            ok = m && add_import(f, m, imports[i]);
        }
        free(imports);
    }

    // 2. bs . set -> one name token, 3. parse (knowing bs.t is a type),
    // 4. module line and renames.
    for (size_t k = 0; ok && k < n; k++) ok = merge_module_names(files[k]);
    if (ok) ok = expand_macros(files, n);    // macros: c-like inside them
    for (size_t k = 0; ok && k < n; k++) {
        cl_file_t *f = files[k];
        char **types = NULL;
        size_t type_count = 0, type_cap = 0;
        import_type_names(f, &types, &type_count);
        header_type_names(f, &types, &type_count);
        type_cap = type_count;
        part_type_names(f, &types, &type_count, &type_cap);
        f->tree = parse(f->path, &f->tokens, (const char *const *)types,
                        type_count);
        ok = f->tree != NULL;
        if (ok) hide_defaults(f);
        for (size_t i = 0; i < type_count; i++) free(types[i]);
        free(types);
    }
    for (size_t k = 0; ok && k < n; k++) {
        cl_file_t *f = files[k];
        ok = read_module_line(f);
        if (ok && f->part_count && !f->module) {
            // the folder's name: .../fnoline/b.c-l -> fnoline
            const char *end = strrchr(f->path, '/');
            const char *start = end;
            while (start > f->path && start[-1] != '/') start--;
            fprintf(stderr, "%s: error: every file in a module folder starts "
                    "with  #module %.*s\n", f->path, (int)(end - start), start);
            ok = 0;
        }
    }
    for (size_t k = 0; ok && k < n; k++) ok = check_open_imports(files[k]);
    for (size_t k = 0; ok && k < n; k++) {
        ok = module_renames(files[k]);
        if (!ok) break;
        static_blocks(files[k]);        // static { ... }: static in C
        tag_typedefs(files[k]);         // struct point -> also point
    }
    for (size_t k = 0; ok && !prog->names_only && k < n; k++) {
        ok = generic_versions(files[k]);                          // [int]max
    }
    for (size_t k = 0; ok && prog->methods && k < n; k++) {
        ok = type_rewrites(files[k]);   // b.set(x), a $f b
    }
    for (size_t k = 0; ok && prog->methods && k < n; k++) {
        ok = generic_expand(files[k]);  // generics in generics
    }
    if (!ok) return 0;

    for (size_t k = 0; k < n; k++) {
        files[k]->done = 1;
        add_file(&prog->order, &prog->order_count, &prog->order_cap, files[k]);
    }
    return 1;
}
#line 825 "src/load.c-l"
// Loads one file and its imports. `from` / `from_tok` is the import line
// that asked for it (NULL for the file given to clc).
// Returns the file, or NULL on error.
static cl_file_t *load(program_t *prog, const char *path,
                       const cl_file_t *from, const token_t *from_tok,
                       const char *c_module) {
    char *real = realpath(path, NULL);
    if (!real) {
        if (from) {
            char msg[2 * PATH_MAX + 64];
            size_t n = strlen(path);
            snprintf(msg, sizeof msg, "can't find %s (or a module folder %.*s/)",
                     path, (int)(n > CL_EXT_LEN ? n - CL_EXT_LEN : n), path);
            error_at(from, from_tok, msg);
        } else {
            fprintf(stderr, "clc: cannot read %s\n", path);
        }
        return NULL;
    }
    int err;
    cl_file_t *done = loaded(prog, real, from, from_tok, &err);
    if (done || err) {
        free(real);
        return done;
    }

    cl_file_t *f = file_read(path);
    if (!f) {
        free(real);
        return NULL;
    }
    f->real_path = real;
    add_file(&prog->files, &prog->count, &prog->cap, f);   // freed with prog
    if (c_module) {
        f->c_module = copy_string(c_module, strlen(c_module));
        if (!check_c_module(prog, f)) return NULL;
    }
    return load_group(prog, &f, 1) ? f : NULL;
}
#line 865 "src/load.c-l"
// #import bitset  with a folder bitset/: all its .c-l files are one
// module. Returns its first file (they all have f->parts).
static cl_file_t *load_folder(program_t *prog, const char *dir,
                              const cl_file_t *from, const token_t *from_tok,
                              const char *c_module) {
    size_t n;
    char **paths = folder_files(dir, &n);
    if (n == 0) {
        char msg[PATH_MAX + 64];
        snprintf(msg, sizeof msg, "the folder %s/ has no .c-l files", dir);
        if (from) error_at(from, from_tok, msg);
        else fprintf(stderr, "clc: %s\n", msg);
        free(paths);
        return NULL;
    }
    cl_file_t **parts = calloc(n, sizeof *parts);
    if (!parts) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    cl_file_t *result = NULL;
    int ok = 1;
    for (size_t k = 0; ok && k < n; k++) {
        char *real = realpath(paths[k], NULL);
        if (!real) {
            fprintf(stderr, "clc: cannot read %s\n", paths[k]);
            ok = 0;
            break;
        }
        if (k == 0) {
            int err;
            cl_file_t *done = loaded(prog, real, from, from_tok, &err);
            if (done || err) {
                free(real);
                result = done;
                ok = 0;
                break;
            }
        }
        cl_file_t *f = file_read(paths[k]);
        if (!f) {
            free(real);
            ok = 0;
            break;
        }
        f->real_path = real;
        f->parts = parts;
        f->part_count = n;
        add_file(&prog->files, &prog->count, &prog->cap, f);
        parts[k] = f;
        if (c_module) f->c_module = copy_string(c_module, strlen(c_module));
    }
    for (size_t k = 0; k < n; k++) free(paths[k]);
    free(paths);
    if (!ok) {
        // files read so far are freed with prog; the list goes with the first
        if (parts[0]) parts[0]->owns_parts = 1;
        else free(parts);
        return result;
    }
    parts[0]->owns_parts = 1;
    if (c_module && !check_c_module(prog, parts[0])) return NULL;
    return load_group(prog, parts, n) ? parts[0] : NULL;
}
#line 1002 "src/load.c-l"
// Loads clc's slice code (cl_slices), not a file of the C output.
static int load_slices(program_t *prog) {
    cl_file_t *f = file_from_text(CL_SLICE_PATH, cl_checks ? slice_code_checked : slice_code);
    if (!f) return 0;
    size_t order = prog->order_count;
    int ok = load_group(prog, &f, 1);
    prog->order_count = order;            // its versions only, with the code using them
    if (!ok) {
        file_free(f);
        return 0;
    }
    cl_slices = f;
    return 1;
}
#line 1017 "src/load.c-l"
int load_program(const char *path, program_t *prog, int methods) {
    prog->methods = methods;
    // the project root: the folder of the file given to clc (of a folder
    // module given to clc: the folder it is in)
    {
        char *p = copy_string(path, strlen(path));
        size_t n = strlen(p);
        while (n > 1 && p[n - 1] == '/') p[--n] = '\0';
        prog->root_dir = dir_of(p);
        free(p);
        prog->root_real = realpath(*prog->root_dir ? prog->root_dir : ".", NULL);
    }
    prog->home = find_home();                    // std/
    // library folders: -M dir (already in lib_dirs), then CLC_PATH (a:b)
    const char *env = getenv("CLC_PATH");
    while (env && *env) {
        const char *end = strchr(env, ':');
        size_t len = end ? (size_t)(end - env) : strlen(env);
        if (len) {
            prog->lib_dirs = realloc(prog->lib_dirs, (prog->lib_count + 1) *
                                     sizeof *prog->lib_dirs);
            if (!prog->lib_dirs) {
                fprintf(stderr, "clc: out of memory\n");
                exit(1);
            }
            prog->lib_dirs[prog->lib_count++] = copy_string(env, len);
        }
        env = end ? end + 1 : NULL;
    }
    // A compiler clc hasn't seen before: expand the standard C headers
    // now, once, so programs don't wait for them later.
    if (platform()->fresh) sys_headers_prefill();
    if (!cl_slices && !load_slices(prog)) return 0;
    if (is_folder(path)) {                       // a folder module
        char *dir = copy_string(path, strlen(path));
        size_t n = strlen(dir);
        while (n > 1 && dir[n - 1] == '/') dir[--n] = '\0';
        int ok = load_folder(prog, dir, NULL, NULL, NULL) != NULL;
        free(dir);
        return ok;
    }
    return load(prog, path, NULL, NULL, NULL) != NULL;
}
#line 1061 "src/load.c-l"
void program_free(program_t *prog) {
    free(prog->home);
    prog->home = NULL;
    for (size_t i = 0; i < prog->lib_count; i++) free(prog->lib_dirs[i]);
    free(prog->lib_dirs);
    free(prog->root_dir);
    free(prog->root_real);
    prog->lib_dirs = NULL;
    prog->lib_count = 0;
    prog->root_dir = NULL;
    prog->root_real = NULL;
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
