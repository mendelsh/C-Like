// clc — the c-like compiler
//
// Usage:
//   clc foo.cl            write foo.c, then run the C compiler to build foo
//   clc -emit-c foo.cl    only write foo.c
//   clc -print-c foo.cl   only print the C code (nothing is written)
//   clc -tokens foo.cl    only print the tokens (to see what the lexer does)
//   clc -ast foo.cl       only print the tree (to see what the parser does)
//
// Steps from foo.cl to C code:
//   1. macro_translate: #macro ... #endmacro -> #define
//   2. lex: split into tokens
//   3. parse: build a tree from the tokens (not used for the output yet)
//   4. emit_c: write the C code from the tokens
//
// The C compiler is "cc", or whatever the CC environment variable says.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "emit.h"
#include "lexer.h"
#include "macro.h"
#include "parser.h"
#include "util.h"

enum clc_mode {
    MODE_BUILD,     // write foo.c and run the C compiler
    MODE_EMIT_C,    // only write foo.c
    MODE_PRINT_C,   // only print the C code
    MODE_TOKENS,    // only print the tokens
    MODE_AST,       // only print the tree
};

static void usage(void) {
    fprintf(stderr,
        "usage: clc [option] <file.cl>\n"
        "  (no option)   write file.c and build the program\n"
        "  -emit-c       only write file.c\n"
        "  -print-c      only print the C code\n"
        "  -tokens       only print the tokens\n"
        "  -ast          only print the tree\n");
}

// Prints one token per line: line:col KIND text
static void print_tokens(const token_list_t *tokens) {
    for (size_t i = 0; i < tokens->count; i++) {
        const token_t *t = &tokens->items[i];
        printf("%4u:%-3u %-9s %.*s\n", t->line, t->col,
               token_kind_name(t->kind), (int)t->len, t->start);
    }
}

// Writes the C code to out. The #line makes C compiler errors point at
// the .cl file instead of the generated .c file.
static int write_c(FILE *out, const char *cl_path,
                   const char *source, size_t len) {
    fprintf(out, "#line 1 \"%s\"\n", cl_path);
    if (len == 0) return 1;
    return fwrite(source, 1, len, out) == len;
}

// Returns a new string: path without its ".cl" ending, or NULL if the
// path does not end with ".cl".
static char *strip_cl_ext(const char *path) {
    size_t n = strlen(path);
    if (n < 4 || strcmp(path + n - 3, ".cl") != 0) return NULL;

    char *base = malloc(n - 3 + 1);
    if (!base) return NULL;
    memcpy(base, path, n - 3);
    base[n - 3] = '\0';
    return base;
}

int main(int argc, char **argv) {
    enum clc_mode mode = MODE_BUILD;
    const char *cl_path = NULL;

    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];

        if (strcmp(arg, "-emit-c") == 0) {
            mode = MODE_EMIT_C;
        } else if (strcmp(arg, "-print-c") == 0) {
            mode = MODE_PRINT_C;
        } else if (strcmp(arg, "-tokens") == 0) {
            mode = MODE_TOKENS;
        } else if (strcmp(arg, "-ast") == 0) {
            mode = MODE_AST;
        } else if (arg[0] == '-') {
            fprintf(stderr, "clc: unknown option %s\n", arg);
            usage();
            return 1;
        } else if (cl_path) {
            fprintf(stderr, "clc: only one input file is allowed\n");
            return 1;
        } else {
            cl_path = arg;
        }
    }

    if (!cl_path) {
        usage();
        return 1;
    }

    char *base = strip_cl_ext(cl_path);
    if (!base) {
        fprintf(stderr, "clc: %s: file name must end with .cl\n", cl_path);
        return 1;
    }

    size_t len;
    char *source = read_file(cl_path, &len);
    if (!source) {
        fprintf(stderr, "clc: cannot read %s\n", cl_path);
        return 1;
    }

    strbuf_t macros_done = {0};
    if (!macro_translate(cl_path, source, len, &macros_done)) return 1;
    // An empty file gives no text at all; use "" so we always have a string.
    const char *code = macros_done.data ? macros_done.data : "";

    token_list_t tokens = {0};
    if (!lex(cl_path, code, macros_done.len, &tokens)) return 1;

    if (mode == MODE_TOKENS) {
        print_tokens(&tokens);
        token_list_free(&tokens);
        strbuf_free(&macros_done);
        free(source);
        free(base);
        return 0;
    }

    node_t *tree = parse(cl_path, &tokens);
    if (!tree) return 1;

    if (mode == MODE_AST) {
        node_print(tree, &tokens);
        node_free(tree);
        token_list_free(&tokens);
        strbuf_free(&macros_done);
        free(source);
        free(base);
        return 0;
    }

    // The tree is not used for the output yet: that starts with <<<.
    node_free(tree);

    strbuf_t c = {0};
    emit_c(code, &tokens, &c);
    token_list_free(&tokens);
    strbuf_free(&macros_done);

    if (mode == MODE_PRINT_C) {
        int ok = write_c(stdout, cl_path, c.data, c.len);
        strbuf_free(&c);
        free(source);
        free(base);
        return ok ? 0 : 1;
    }

    // foo.cl -> foo.c
    size_t base_len = strlen(base);
    char *c_path = malloc(base_len + 3);
    memcpy(c_path, base, base_len);
    memcpy(c_path + base_len, ".c", 3);

    FILE *out = fopen(c_path, "wb");
    int ok = out && write_c(out, cl_path, c.data, c.len);
    if (out && fclose(out) != 0) ok = 0;
    if (!ok) {
        fprintf(stderr, "clc: cannot write %s\n", c_path);
        return 1;
    }

    int status = 0;
    if (mode == MODE_BUILD) {
        // Run the C compiler: cc -o foo foo.c
        const char *cc = getenv("CC");
        if (!cc || !*cc) cc = "cc";

        size_t cmd_size = strlen(cc) + strlen(base) + strlen(c_path) + 32;
        char *cmd = malloc(cmd_size);
        snprintf(cmd, cmd_size, "%s -o \"%s\" \"%s\"", cc, base, c_path);
        status = system(cmd);
        free(cmd);
    }

    free(c_path);
    strbuf_free(&c);
    free(source);
    free(base);

    return status == 0 ? 0 : 1;
}
