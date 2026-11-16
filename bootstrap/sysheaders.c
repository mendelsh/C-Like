#define _XOPEN_SOURCE 700
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>

#line 1 "src/sysheaders.c-l"
// popen, getpid, stat are POSIX, not plain C.

#line 4 "src/sysheaders.c-l"
#include "sysheaders.h"
#line 6 "src/sysheaders.c-l"
#include <stdio.h>
#line 7 "src/sysheaders.c-l"
#include <stdlib.h>
#line 8 "src/sysheaders.c-l"
#include <string.h>
#line 9 "src/sysheaders.c-l"
#include <sys/stat.h>
#line 10 "src/sysheaders.c-l"
#include <unistd.h>
#line 12 "src/sysheaders.c-l"
#include "platform.h"
#line 13 "src/sysheaders.c-l"
#include "util.h"
#line 15 "src/sysheaders.c-l"
// The cache file starts with this line, then one line per header file
// the text came from ("dep <time> <size> <path>"), then "text", then the
// expanded text itself.
#define CACHE_VERSION "clc-system-header 1"

#line 22 "src/sysheaders.c-l"
static int safe_name(const char *name);
#line 33 "src/sysheaders.c-l"
static char *cache_file(const platform_t *p, const char *name);
#line 51 "src/sysheaders.c-l"
static char *read_cache(const char *path, size_t *len);
#line 89 "src/sysheaders.c-l"
static void add_dep(strbuf_t *deps, const char *line);
#line 114 "src/sysheaders.c-l"
static char *expand(const platform_t *p, const char *name, size_t *len,
                    strbuf_t *deps);
#line 146 "src/sysheaders.c-l"
char *sys_header_text(const char *name, size_t *len);
#line 184 "src/sysheaders.c-l"
void sys_headers_prefill(void);
#line 20 "src/sysheaders.c-l"
// Only plain header names (no spaces, quotes, ...): they go into a shell
// command.
static int safe_name(const char *name) {
    if (!*name) return 0;
    for (const char *c = name; *c; c++) {
        if (!((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') ||
              (*c >= '0' && *c <= '9') || strchr("_./-+", *c))) {
            return 0;
        }
    }
    return strstr(name, "..") == NULL;
}
#line 33 "src/sysheaders.c-l"
static char *cache_file(const platform_t *p, const char *name) {
    char *dir = cache_dir();
    if (!dir) return NULL;
    strbuf_t key = {0};
    strbuf_add_str(&key, p->key);
    strbuf_add_str(&key, "|");
    strbuf_add_str(&key, name);
    char file[48];
    snprintf(file, sizeof file, "/hdr-%016llx.txt", text_hash(key.data));
    strbuf_free(&key);
    strbuf_t b = {0};
    strbuf_add_str(&b, dir);
    strbuf_add_str(&b, file);
    free(dir);
    return b.data;
}
#line 50 "src/sysheaders.c-l"
// The cached text, if every header file it came from is unchanged.
static char *read_cache(const char *path, size_t *len) {
    size_t size;
    char *data = read_file(path, &size);
    if (!data) return NULL;

    char *line = data;
    char *end = strchr(line, '\n');
    if (!end || strncmp(line, "clc-system-header 1" "\n", strlen("clc-system-header 1") + 1) != 0) {
        free(data);
        return NULL;
    }
    line = end + 1;
    while (strncmp(line, "dep ", 4) == 0) {
        end = strchr(line, '\n');
        if (!end) break;
        *end = '\0';
        long long mtime, fsize;
        int used = 0;
        struct stat st;
        if (sscanf(line + 4, "%lld %lld %n", &mtime, &fsize, &used) != 2 ||
            stat(line + 4 + used, &st) != 0 ||
            (long long)st.st_mtime != mtime || (long long)st.st_size != fsize) {
            free(data);                          // a header changed: redo
            return NULL;
        }
        line = end + 1;
    }
    if (strncmp(line, "text\n", 5) != 0) {
        free(data);
        return NULL;
    }
    line += 5;
    *len = size - (size_t)(line - data);
    memmove(data, line, *len + 1);
    return data;
}
#line 88 "src/sysheaders.c-l"
// "# 12 "/usr/include/stdio.h" 2 3": adds the path to deps (once).
static void add_dep(strbuf_t *deps, const char *line) {
    const char *q = strchr(line, '"');
    if (!q) return;
    const char *e = strchr(q + 1, '"');
    if (!e || q[1] == '<') return;               // <built-in>, <stdin>
    strbuf_t path = {0};
    strbuf_add(&path, q + 1, (size_t)(e - q - 1));
    struct stat st;
    if (stat(path.data, &st) == 0) {
        char dep[64];
        snprintf(dep, sizeof dep, "dep %lld %lld ", (long long)st.st_mtime,
                 (long long)st.st_size);
        strbuf_t line_text = {0};
        strbuf_add_str(&line_text, dep);
        strbuf_add_str(&line_text, path.data);
        strbuf_add_str(&line_text, "\n");
        if (!deps->data || !strstr(deps->data, line_text.data)) {
            strbuf_add_str(deps, line_text.data);
        }
        strbuf_free(&line_text);
    }
    strbuf_free(&path);
}
#line 113 "src/sysheaders.c-l"
// Asks the compiler: echo '#include <name>' | cc -E -x c -
static char *expand(const platform_t *p, const char *name, size_t *len,
                    strbuf_t *deps) {
    strbuf_t cmd = {0};
    strbuf_add_str(&cmd, "printf '#include <%s>\\n' '");
    strbuf_add_str(&cmd, name);
    strbuf_add_str(&cmd, "' | '");
    strbuf_add_str(&cmd, p->compiler);
    strbuf_add_str(&cmd, "' -E -x c - 2>/dev/null");
    FILE *pipe = popen(cmd.data, "r");
    strbuf_free(&cmd);
    if (!pipe) return NULL;

    strbuf_t text = {0};
    char line[4096];
    while (fgets(line, sizeof line, pipe)) {
        if (line[0] == '#') {
            add_dep(deps, line);                 // "# 1 "file"": where from
            strbuf_add_str(&text, "\n");         // keep the line count
        } else {
            strbuf_add_str(&text, line);
        }
    }
    int status = pclose(pipe);
    if (status != 0 || !deps->data) {            // no such header
        strbuf_free(&text);
        return NULL;
    }
    if (!text.data) strbuf_add(&text, "", 0);
    *len = text.len;
    return text.data;
}
#line 146 "src/sysheaders.c-l"
char *sys_header_text(const char *name, size_t *len) {
    const platform_t *p = platform();
    if (!p->known || p->msvc || !p->compiler || !p->key || !safe_name(name)) {
        return NULL;
    }

    char *file = cache_file(p, name);
    if (file) {
        char *text = read_cache(file, len);
        if (text) {
            free(file);
            return text;
        }
    }

    strbuf_t deps = {0};
    char *text = expand(p, name, len, &deps);
    if (text && file) {
        // write a temporary file, then rename: never half a file
        char suffix[32];
        snprintf(suffix, sizeof suffix, ".%d.tmp", (int)getpid());
        strbuf_t tmp = {0};
        strbuf_add_str(&tmp, file);
        strbuf_add_str(&tmp, suffix);
        FILE *f = fopen(tmp.data, "w");
        if (f) {
            fprintf(f, "%s\n%stext\n", "clc-system-header 1", deps.data);
            fwrite(text, 1, *len, f);
            if (fclose(f) == 0) rename(tmp.data, file);
            else remove(tmp.data);
        }
        strbuf_free(&tmp);
    }
    strbuf_free(&deps);
    free(file);
    return text;
}
#line 184 "src/sysheaders.c-l"
void sys_headers_prefill(void) {
    static const char *standard[] = {
        "assert.h", "complex.h", "ctype.h", "errno.h", "fenv.h", "float.h",
        "inttypes.h", "iso646.h", "limits.h", "locale.h", "math.h",
        "setjmp.h", "signal.h", "stdalign.h", "stdarg.h", "stdatomic.h",
        "stdbool.h", "stddef.h", "stdint.h", "stdio.h", "stdlib.h",
        "stdnoreturn.h", "string.h", "tgmath.h", "threads.h", "time.h",
        "uchar.h", "wchar.h", "wctype.h",
    };
    for (size_t i = 0; i < sizeof standard / sizeof standard[0]; i++) {
        size_t len;
        free(sys_header_text(standard[i], &len));   // a missing one is fine
    }
}
