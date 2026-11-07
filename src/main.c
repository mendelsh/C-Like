// clc — the c-like compiler
//
// Usage:
//   clc foo.cl            write foo.c, then run the C compiler to build foo
//   clc -emit-c foo.cl    only write foo.c
//   clc -print-c foo.cl   only print the C code (nothing is written)
//
// For now the C code is an exact copy of foo.cl, no features yet.
// The C compiler is "cc", or whatever the CC environment variable says.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum clc_mode {
    MODE_BUILD,     // write foo.c and run the C compiler
    MODE_EMIT_C,    // only write foo.c
    MODE_PRINT_C,   // only print the C code
};

static void usage(void) {
    fprintf(stderr,
        "usage: clc [option] <file.cl>\n"
        "  (no option)   write file.c and build the program\n"
        "  -emit-c       only write file.c\n"
        "  -print-c      only print the C code\n");
}

// Reads a whole file into memory. Returns NULL on error.
// The result ends with '\0'; its length (without the '\0') goes in *len.
static char *read_file(const char *path, size_t *len) {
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

// Writes the C code to out. The #line makes C compiler errors point at
// the .cl file instead of the generated .c file.
static int write_c(FILE *out, const char *cl_path,
                   const char *source, size_t len) {
    fprintf(out, "#line 1 \"%s\"\n", cl_path);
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

    if (mode == MODE_PRINT_C) {
        int ok = write_c(stdout, cl_path, source, len);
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
    int ok = out && write_c(out, cl_path, source, len);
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
    free(source);
    free(base);

    return status == 0 ? 0 : 1;
}
