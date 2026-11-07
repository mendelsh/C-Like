#pragma once

#include <stddef.h>

// Reads a whole file into memory. Returns NULL on error.
// The result ends with '\0'; its length (without the '\0') goes in *len.
char *read_file(const char *path, size_t *len);
