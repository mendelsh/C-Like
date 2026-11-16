#define _XOPEN_SOURCE 700
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>

#line 1 "src/platform.c-l"
// popen, realpath, stat, mkdir, getpid are POSIX, not plain C.

#line 4 "src/platform.c-l"
#include "platform.h"
#line 6 "src/platform.c-l"
#include <errno.h>
#line 7 "src/platform.c-l"
#include <limits.h>
#line 8 "src/platform.c-l"
#include <stdio.h>
#line 9 "src/platform.c-l"
#include <stdlib.h>
#line 10 "src/platform.c-l"
#include <string.h>
#line 11 "src/platform.c-l"
#include <sys/stat.h>
#line 12 "src/platform.c-l"
#include <unistd.h>
#line 14 "src/platform.c-l"
#include "util.h"

#line 16 "src/platform.c-l"
// The compiler's built-in macro for each standard type (gcc / clang).
static const struct {
    const char *name;
    const char *macro;
} std_types[STD_COUNT] = {
    {"size_t", "__SIZE_TYPE__"},       {"ptrdiff_t", "__PTRDIFF_TYPE__"},
    {"wchar_t", "__WCHAR_TYPE__"},     {"intmax_t", "__INTMAX_TYPE__"},
    {"uintmax_t", "__UINTMAX_TYPE__"}, {"intptr_t", "__INTPTR_TYPE__"},
    {"uintptr_t", "__UINTPTR_TYPE__"},
    {"int8_t", "__INT8_TYPE__"},       {"int16_t", "__INT16_TYPE__"},
    {"int32_t", "__INT32_TYPE__"},     {"int64_t", "__INT64_TYPE__"},
    {"uint8_t", "__UINT8_TYPE__"},     {"uint16_t", "__UINT16_TYPE__"},
    {"uint32_t", "__UINT32_TYPE__"},   {"uint64_t", "__UINT64_TYPE__"},
    {"char16_t", "__CHAR16_TYPE__"},   {"char32_t", "__CHAR32_TYPE__"},
};
#line 32 "src/platform.c-l"
const char *std_type_name(std_type_t t);
#line 36 "src/platform.c-l"
static char *copy_string(const char *s);
#line 53 "src/platform.c-l"
static void read_fact(platform_t *p, const char *name, const char *value);
#line 80 "src/platform.c-l"
static void read_facts(platform_t *p, FILE *f);
#line 97 "src/platform.c-l"
static int complete(const platform_t *p);
#line 108 "src/platform.c-l"
static void write_facts(const platform_t *p, FILE *f);
#line 128 "src/platform.c-l"
static char *find_program(const char *name);
#line 148 "src/platform.c-l"
unsigned long long text_hash(const char *s);
#line 157 "src/platform.c-l"
char *cache_dir(void);
#line 183 "src/platform.c-l"
static void msvc_facts(platform_t *p);
#line 213 "src/platform.c-l"
const platform_t *platform(void);
#line 312 "src/platform.c-l"
void platform_print(const platform_t *p);
#line 208 "src/platform.c-l"
// ------------------------------------------------------------------

static platform_t loaded;
#line 211 "src/platform.c-l"
static int tried = 0;
#line 32 "src/platform.c-l"
const char *std_type_name(std_type_t t) {
    return std_types[t].name;
}
#line 36 "src/platform.c-l"
static char *copy_string(const char *s) {
    size_t n = strlen(s);
    char *c = malloc(n + 1);
    if (!c) {
        fprintf(stderr, "clc: out of memory\n");
        exit(1);
    }
    memcpy(c, s, n + 1);
    return c;
}
#line 47 "src/platform.c-l"
// ------------------------------------------------------------------
// Reading facts: one "name value" per line, the same for the
// compiler's "#define name value" lines and for the cache file.
// ------------------------------------------------------------------

// Uses one line of facts (the "#define " already removed).
static void read_fact(platform_t *p, const char *name, const char *value) {
    struct {
        const char *name;
        int *field;
    } sizes[] = {
        {"__SIZEOF_SHORT__", &p->size_short},
        {"__SIZEOF_INT__", &p->size_int},
        {"__SIZEOF_LONG__", &p->size_long},
        {"__SIZEOF_LONG_LONG__", &p->size_long_long},
        {"__SIZEOF_POINTER__", &p->size_pointer},
        {"__SIZEOF_FLOAT__", &p->size_float},
        {"__SIZEOF_DOUBLE__", &p->size_double},
        {"__SIZEOF_LONG_DOUBLE__", &p->size_long_double},
    };
    for (size_t i = 0; i < sizeof sizes / sizeof sizes[0]; i++) {
        if (strcmp(name, sizes[i].name) == 0) *sizes[i].field = atoi(value);
    }
    if (strcmp(name, "__CHAR_UNSIGNED__") == 0) p->char_signed = 0;
    for (int i = 0; i < STD_COUNT; i++) {
        if (strcmp(name, std_types[i].macro) == 0) {
            free(p->std[i]);
            p->std[i] = copy_string(value);
        }
    }
}
#line 79 "src/platform.c-l"
// Reads "name value" lines (or "#define name value") from f.
static void read_facts(platform_t *p, FILE *f) {
    char line[512];
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = '\0';
        char *s = line;
        if (strncmp(s, "#define ", 8) == 0) s += 8;
        char *space = strchr(s, ' ');
        if (space) {
            *space = '\0';
            read_fact(p, s, space + 1);
        } else {
            read_fact(p, s, "");                // e.g. __CHAR_UNSIGNED__
        }
    }
}
#line 96 "src/platform.c-l"
// Is everything needed there?
static int complete(const platform_t *p) {
    if (!p->size_short || !p->size_int || !p->size_long ||
        !p->size_long_long || !p->size_pointer) {
        return 0;
    }
    for (int i = 0; i < STD_COUNT; i++) {
        if (!p->std[i]) return 0;
    }
    return 1;
}
#line 108 "src/platform.c-l"
static void write_facts(const platform_t *p, FILE *f) {
    fprintf(f, "__SIZEOF_SHORT__ %d\n", p->size_short);
    fprintf(f, "__SIZEOF_INT__ %d\n", p->size_int);
    fprintf(f, "__SIZEOF_LONG__ %d\n", p->size_long);
    fprintf(f, "__SIZEOF_LONG_LONG__ %d\n", p->size_long_long);
    fprintf(f, "__SIZEOF_POINTER__ %d\n", p->size_pointer);
    fprintf(f, "__SIZEOF_FLOAT__ %d\n", p->size_float);
    fprintf(f, "__SIZEOF_DOUBLE__ %d\n", p->size_double);
    fprintf(f, "__SIZEOF_LONG_DOUBLE__ %d\n", p->size_long_double);
    if (!p->char_signed) fprintf(f, "__CHAR_UNSIGNED__\n");
    for (int i = 0; i < STD_COUNT; i++) {
        fprintf(f, "%s %s\n", std_types[i].macro, p->std[i]);
    }
}
#line 123 "src/platform.c-l"
// ------------------------------------------------------------------
// Finding the compiler and the cache
// ------------------------------------------------------------------

// The full path of program `name` (searched in PATH if it has no /).
static char *find_program(const char *name) {
    if (strchr(name, '/')) return realpath(name, NULL);

    const char *path = getenv("PATH");
    if (!path) return NULL;
    while (*path) {
        size_t n = strcspn(path, ":");
        strbuf_t b = {0};
        strbuf_add(&b, path, n);
        strbuf_add_str(&b, "/");
        strbuf_add_str(&b, name);
        char *real = realpath(b.data, NULL);
        strbuf_free(&b);
        if (real) return real;
        path += n;
        if (*path == ':') path++;
    }
    return NULL;
}
#line 148 "src/platform.c-l"
unsigned long long text_hash(const char *s) {
    unsigned long long h = 1469598103934665603ULL;
    for (; *s; s++) {
        h ^= (unsigned char)*s;
        h *= 1099511628211ULL;
    }
    return h;
}
#line 157 "src/platform.c-l"
char *cache_dir(void) {
    strbuf_t b = {0};
    const char *env = getenv("CLC_CACHE");
    const char *xdg = getenv("XDG_CACHE_HOME");
    const char *home = getenv("HOME");
    if (env && *env) {
        strbuf_add_str(&b, env);
    } else if (xdg && *xdg) {
        strbuf_add_str(&b, xdg);
        strbuf_add_str(&b, "/clc");
    } else if (home && *home) {
        strbuf_add_str(&b, home);
        strbuf_add_str(&b, "/.cache");
        mkdir(b.data, 0755);
        strbuf_add_str(&b, "/clc");
    } else {
        return NULL;
    }
    if (mkdir(b.data, 0755) != 0 && errno != EEXIST) {
        strbuf_free(&b);
        return NULL;
    }
    return b.data;
}
#line 182 "src/platform.c-l"
// MSVC can't list its facts; on 64-bit Windows they are always these.
static void msvc_facts(platform_t *p) {
    const char *facts =
        "__SIZEOF_SHORT__ 2\n__SIZEOF_INT__ 4\n__SIZEOF_LONG__ 4\n"
        "__SIZEOF_LONG_LONG__ 8\n__SIZEOF_POINTER__ 8\n__SIZEOF_FLOAT__ 4\n"
        "__SIZEOF_DOUBLE__ 8\n__SIZEOF_LONG_DOUBLE__ 8\n";
    char line[64];
    for (const char *s = facts; *s;) {
        size_t n = strcspn(s, "\n");
        memcpy(line, s, n);
        line[n] = '\0';
        char *space = strchr(line, ' ');
        *space = '\0';
        read_fact(p, line, space + 1);
        s += n + 1;
    }
    const char *types[STD_COUNT] = {
        "unsigned long long", "long long", "unsigned short", "long long",
        "unsigned long long", "long long", "unsigned long long",
        "signed char", "short", "int", "long long",
        "unsigned char", "unsigned short", "unsigned int", "unsigned long long",
        "unsigned short", "unsigned int",
    };
    for (int i = 0; i < STD_COUNT; i++) p->std[i] = copy_string(types[i]);
}
#line 213 "src/platform.c-l"
const platform_t *platform(void) {
    if (tried) return &loaded;
    tried = 1;
    platform_t *p = &loaded;
    p->char_signed = 1;              // unless __CHAR_UNSIGNED__ says so

    const char *cc = getenv("CC");
    if (!cc || !*cc) cc = "cc";
    char *compiler = find_program(cc);
    if (!compiler) {
        p->source = "no C compiler found: types that depend on the "
                    "platform are not known";
        return p;
    }

    p->compiler = compiler;
    const char *base = strrchr(compiler, '/');
    base = base ? base + 1 : compiler;
    if (strcmp(base, "cl") == 0 || strcmp(base, "cl.exe") == 0) {
        msvc_facts(p);
        p->known = 1;
        p->msvc = 1;
        p->source = "built in (MSVC, 64-bit Windows)";
        return p;
    }

    // The cache file's name comes from the compiler's path, size and
    // time: a new compiler version gets a new file.
    struct stat st;
    char key[PATH_MAX + 64];
    if (stat(compiler, &st) != 0) st.st_size = 0, st.st_mtime = 0;
    snprintf(key, sizeof key, "%s|%lld|%lld", compiler,
             (long long)st.st_size, (long long)st.st_mtime);
    p->key = copy_string(key);

    char *dir = cache_dir();
    strbuf_t file = {0};
    if (dir) {
        char name[64];
        snprintf(name, sizeof name, "/facts-%016llx.txt", text_hash(key));
        strbuf_add_str(&file, dir);
        strbuf_add_str(&file, name);
        free(dir);

        FILE *f = fopen(file.data, "r");
        if (f) {
            read_facts(p, f);
            fclose(f);
            if (complete(p)) {
                p->known = 1;
                p->source = "cached (asked the C compiler before)";
                strbuf_free(&file);
                return p;
            }
        }
    }

    // Ask the compiler: cc -dM -E lists its built-in macros.
    strbuf_t cmd = {0};
    strbuf_add_str(&cmd, "'");
    strbuf_add_str(&cmd, compiler);
    strbuf_add_str(&cmd, "' -dM -E -x c /dev/null 2>/dev/null");
    FILE *pipe = popen(cmd.data, "r");
    strbuf_free(&cmd);
    if (pipe) {
        read_facts(p, pipe);
        pclose(pipe);
    }

    if (!complete(p)) {
        p->source = "the C compiler didn't tell its facts: types that "
                    "depend on the platform are not known";
        strbuf_free(&file);
        return p;
    }
    p->known = 1;
    p->fresh = 1;
    p->source = "asked the C compiler (now cached)";

    // Save it: write a temporary file, then rename, so two clc running
    // at the same time never see half a file.
    if (file.data) {
        strbuf_t tmp = {0};
        char suffix[32];
        snprintf(suffix, sizeof suffix, ".%d.tmp", (int)getpid());
        strbuf_add_str(&tmp, file.data);
        strbuf_add_str(&tmp, suffix);
        FILE *f = fopen(tmp.data, "w");
        if (f) {
            write_facts(p, f);
            if (fclose(f) == 0) rename(tmp.data, file.data);
            else remove(tmp.data);
        }
        strbuf_free(&tmp);
    }
    strbuf_free(&file);
    return p;
}
#line 312 "src/platform.c-l"
void platform_print(const platform_t *p) {
    printf("source:       %s\n", p->source);
    if (!p->known) return;
    printf("char:         %s\n", p->char_signed ? "signed" : "unsigned");
    printf("sizes:        short %d, int %d, long %d, long long %d, "
           "pointer %d\n", p->size_short, p->size_int, p->size_long,
           p->size_long_long, p->size_pointer);
    printf("              float %d, double %d, long double %d\n",
           p->size_float, p->size_double, p->size_long_double);
    for (int i = 0; i < STD_COUNT; i++) {
        printf("%-13s %s\n", std_types[i].name, p->std[i]);
    }
}
