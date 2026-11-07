#pragma once

#include <stddef.h>

#include "util.h"

/* Turns multi-line macros into normal C #define:

       #macro MAX(a, b)
           ((a) > (b) ? (a) : (b))
       #endmacro

   becomes

       #define MAX(a, b) \
           ((a) > (b) ? (a) : (b)) \
       (empty line)
*/
//
// Every other line is copied as-is. The output has the same number of
// lines as the input, so line numbers in C errors stay correct.
//
// Returns 1 on success. On error prints "path:line: error: ..." and
// returns 0.
int macro_translate(const char *path, const char *src, size_t len,
                    strbuf_t *out);
