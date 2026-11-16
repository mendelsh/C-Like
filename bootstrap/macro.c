#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>

#line 1 "src/macro.c-l"
#include "macro.h"
#line 3 "src/macro.c-l"
#include <stdio.h>
#line 4 "src/macro.c-l"
#include <string.h>

#line 6 "src/macro.c-l"
static int is_space(char c);
#line 12 "src/macro.c-l"
static int is_directive(const char *line, size_t len, const char *name,
                        size_t *after);
#line 33 "src/macro.c-l"
static size_t find_line_comment(const char *s, size_t len, int *in_block);
#line 69 "src/macro.c-l"
static void add_macro_line(strbuf_t *out, const char *s, size_t len,
                           int *in_block);
#line 80 "src/macro.c-l"
int macro_translate(const char *path, const char *src, size_t len,
                    strbuf_t *out);
#line 6 "src/macro.c-l"
static int is_space(char c) {
    return c == ' ' || c == '\t';
}
#line 10 "src/macro.c-l"
// Is this line "#name" (spaces allowed before and after the #)?
// If yes, *after is set to the position right after the name.
static int is_directive(const char *line, size_t len, const char *name,
                        size_t *after) {
    size_t i = 0;
    while (i < len && is_space(line[i])) i++;
    if (i == len || line[i] != '#') return 0;
    i++;
    while (i < len && is_space(line[i])) i++;

    size_t n = strlen(name);
    if (len - i < n || memcmp(line + i, name, n) != 0) return 0;
    i += n;
    if (i < len && !is_space(line[i])) return 0;   // e.g. "#macros"

    *after = i;
    return 1;
}
#line 29 "src/macro.c-l"
// Looks at one line of C code, skipping strings and /* */ comments.
// *in_block says if we are inside a /* */ comment; it is updated and
// carried over to the next line.
// Returns where a // comment starts, or len if the line has none.
static size_t find_line_comment(const char *s, size_t len, int *in_block) {
    size_t i = 0;
    while (i < len) {
        if (*in_block) {
            if (s[i] == '*' && i + 1 < len && s[i + 1] == '/') {
                *in_block = 0;
                i += 2;
            } else {
                i++;
            }
            continue;
        }

        char c = s[i];
        if (c == '/' && i + 1 < len && s[i + 1] == '/') return i;
        if (c == '/' && i + 1 < len && s[i + 1] == '*') {
            *in_block = 1;
            i += 2;
            continue;
        }
        if (c == '"' || c == '\'') {
            i++;
            while (i < len && s[i] != c) {
                if (s[i] == '\\') i++;   // skip escaped char, like \"
                i++;
            }
        }
        i++;
    }
    return len;
}
#line 65 "src/macro.c-l"
// Adds one line of a macro to out, ending it with " \".
//
// A // comment is removed first: in C, "\" at the end of a // comment
// would pull the NEXT line into the comment too.
static void add_macro_line(strbuf_t *out, const char *s, size_t len,
                           int *in_block) {
    len = find_line_comment(s, len, in_block);
    while (len > 0 && is_space(s[len - 1])) len--;

    strbuf_add(out, s, len);
    if (len == 0 || s[len - 1] != '\\') {
        strbuf_add_str(out, len == 0 ? "\\" : " \\");
    }
}
#line 80 "src/macro.c-l"
int macro_translate(const char *path, const char *src, size_t len,
                    strbuf_t *out) {
    int in_macro = 0;           // between #macro and #endmacro?
    unsigned macro_line = 0;    // line of the current #macro
    int in_block = 0;           // inside a /* */ comment?
    unsigned line_no = 0;
    size_t pos = 0;

    while (pos < len) {
        line_no++;

        // The line is src[pos .. end); the line ending is src[end .. next).
        size_t end = pos;
        while (end < len && src[end] != '\n') end++;
        size_t next = end < len ? end + 1 : end;
        if (end > pos && src[end - 1] == '\r') end--;

        const char *line = src + pos;
        size_t line_len = end - pos;
        size_t after;

        if (!in_block && is_directive(line, line_len, "macro", &after)) {
            if (in_macro) {
                report("%s:%u: error: #macro inside #macro "
                        "(#macro on line %u has no #endmacro)\n",
                        path, line_no, macro_line);
                return 0;
            }

            size_t rest = after;
            while (rest < line_len && is_space(line[rest])) rest++;
            if (rest == line_len) {
                report("%s:%u: error: #macro needs a name\n",
                        path, line_no);
                return 0;
            }

            in_macro = 1;
            macro_line = line_no;
            strbuf_add_str(out, "#define");
            add_macro_line(out, line + after, line_len - after, &in_block);

        } else if (!in_block && is_directive(line, line_len, "endmacro", &after)) {
            if (!in_macro) {
                report("%s:%u: error: #endmacro without #macro\n",
                        path, line_no);
                return 0;
            }

            size_t rest = after;
            while (rest < line_len && is_space(line[rest])) rest++;
            if (rest != line_len) {
                report("%s:%u: error: unexpected text after "
                        "#endmacro\n", path, line_no);
                return 0;
            }

            // The line before ended with "\", so this empty line ends
            // the #define.
            in_macro = 0;

        } else if (in_macro) {
            add_macro_line(out, line, line_len, &in_block);

        } else {
            find_line_comment(line, line_len, &in_block);
            strbuf_add(out, line, line_len);
        }

        strbuf_add(out, src + end, next - end);   // the line ending
        pos = next;
    }

    if (in_macro) {
        report("%s:%u: error: #macro has no #endmacro\n",
                path, macro_line);
        return 0;
    }

    return 1;
}
