// clc — the c-like compiler
//
// Usage: clc foo.cl
//   1. reads foo.cl
//   2. writes foo.c   (for now: an exact copy, no features yet)
//   3. runs the C compiler to build foo
//
// The C compiler is "cc", or whatever the CC environment variable says.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

// Writes the C output. The #line makes C compiler errors point at the
// .cl file instead of the generated .c file.
static int write_c_file(const char *path, const char *cl_path,
                        const char *data, size_t len) {
    FILE *f = fopen(path, "wb");
    if (!f) return 0;

    fprintf(f, "#line 1 \"%s\"\n", cl_path);
    size_t put = fwrite(data, 1, len, f);

    int ok = (put == len);
    if (fclose(f) != 0) ok = 0;
    return ok;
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
    if (argc != 2) {
        fprintf(stderr, "usage: clc <file.cl>\n");
        return 1;
    }

    const char *cl_path = argv[1];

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

    // foo.cl -> foo.c
    size_t base_len = strlen(base);
    char *c_path = malloc(base_len + 3);
    memcpy(c_path, base, base_len);
    memcpy(c_path + base_len, ".c", 3);

    if (!write_c_file(c_path, cl_path, source, len)) {
        fprintf(stderr, "clc: cannot write %s\n", c_path);
        return 1;
    }

    // Run the C compiler: cc -o foo foo.c
    const char *cc = getenv("CC");
    if (!cc || !*cc) cc = "cc";

    size_t cmd_size = strlen(cc) + strlen(base) + strlen(c_path) + 32;
    char *cmd = malloc(cmd_size);
    snprintf(cmd, cmd_size, "%s -o \"%s\" \"%s\"", cc, base, c_path);

    int status = system(cmd);

    free(cmd);
    free(c_path);
    free(source);
    free(base);

    return status == 0 ? 0 : 1;
}
