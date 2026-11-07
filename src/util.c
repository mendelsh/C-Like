#include "util.h"

#include <stdio.h>
#include <stdlib.h>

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
