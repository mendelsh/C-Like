#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>

#line 1 "src/main.c-l"
// clc — the c-like compiler
//
// Usage:
//   clc foo.c-l              write foo.c, then run the C compiler to build
//                            foo
//   clc -emit-c foo.c-l      only write foo.c
//   clc -print-c foo.c-l     only print the C code (nothing is written)
//   clc -emit-h bitset.c-l   write bitset.h: module bitset for plain C code
//                            (with clc -emit-c bitset.c-l for its C code; a
//                            folder module: clc -emit-h bitset, the folder)
//   clc -print-h bitset.c-l  only print the .h
//   clc -tokens foo.c-l      only print the tokens (to see what the lexer
//                            does)
//   clc -ast foo.c-l         only print the tree (to see what the parser
//                            does)
//   clc -types foo.c-l       only print every expression with its type
//   clc -decls foo.c-l       only print every declared name with its type
//                            as a tree, in words (and check that each
//                            declaration reads back as it was written)
//   clc -facts               show what clc knows about the platform (type
//                            sizes, what uint64_t is, ...; see platform.h)
//   clc -run foo.c-l a b     build foo with -O2, then run it with arguments
//                            a b (clc's exit code is the program's exit
//                            code)
//
//   -O0 -O1 -O2 -O3 -Os      optimization for the C compiler (default: -O2
//                            with -run, the C compiler's own default
//                            otherwise)
//   -M dir                   #import also looks in dir: first next to the
//                            importing file, then in the project root (the
//                            folder of foo.c-l), then each -M dir, then
//                            each folder in CLC_PATH (a:b)
//   -o path                  the program is path (its C code path.c, so
//                            nothing is written next to the .c-l files);
//                            with -emit-c / -emit-h: the file to write
//   -lm -L dir -I dir -DX=1 -UX -Wall -f... -m... -g -std=... -pthread
//   -static                  for the C compiler (before foo.c-l), written
//                            after foo.c on its command line
//
// Steps from foo.c-l to C code:
//   1. load_program: for foo.c-l and every file it imports (load.c):
//        macro_translate: #macro ... #endmacro -> #define
//        lex: split into tokens
//        parse: build a tree from the tokens
//   2. emit_files for each file, imported files first: write the C code
//      in the order of order.h (types, prototypes, variables, functions)
//      (tokens copied as-is, except nodes like a <<< b that need other
//      C code), and the helpers once at the top if any file needs them
//
// The C compiler is "cc", or whatever the CC environment variable says.

#include <stdio.h>
#line 53 "src/main.c-l"
#include <stdlib.h>
#line 54 "src/main.c-l"
#include <string.h>
#line 55 "src/main.c-l"
#include <sys/stat.h>
#line 56 "src/main.c-l"
#include <sys/wait.h>
#line 58 "src/main.c-l"
#include "emit.h"
#line 59 "src/main.c-l"
#include "lexer.h"
#line 60 "src/main.c-l"
#include "load.h"
#line 61 "src/main.c-l"
#include "order.h"
#line 62 "src/main.c-l"
#include "parser.h"
#line 63 "src/main.c-l"
#include "platform.h"
#line 64 "src/main.c-l"
#include "types.h"
#line 65 "src/main.c-l"
#include "typetree.h"
#line 66 "src/main.c-l"
#include "util.h"

#line 68 "src/main.c-l"
enum clc_mode {
    MODE_BUILD,     // write foo.c and run the C compiler
    MODE_EMIT_C,    // only write foo.c
    MODE_PRINT_C,   // only print the C code
    MODE_TOKENS,    // only print the tokens
    MODE_AST,       // only print the tree
    MODE_TYPES,     // only print the expressions' types
    MODE_DECLS,     // only print the declarations' type trees
    MODE_EXPAND,    // only print the file with its macros expanded
    MODE_RUN,       // build, then run the program
    MODE_EMIT_H,    // only write a module's .h (for C code)
    MODE_PRINT_H,   // only print it
}; typedef enum clc_mode clc_mode;
#line 86 "src/main.c-l"
static int c_flag(const char *arg, int has_next);
#line 103 "src/main.c-l"
static void usage(void);
#line 133 "src/main.c-l"
static void add_quoted(strbuf_t *cmd, const char *text);
#line 144 "src/main.c-l"
static int run_command(const strbuf_t *cmd);
#line 152 "src/main.c-l"
static void print_tokens(const token_list_t *tokens);
#line 161 "src/main.c-l"
static int write_c(FILE *out, const strbuf_t *c);
#line 168 "src/main.c-l"
static char *strip_cl_ext(const char *path);
#line 179 "src/main.c-l"
int main(int argc, char **argv);
#line 82 "src/main.c-l"
// A flag for the C compiler (written before file.c-l): -lm, -L dir,
// -I dir, -DNAME=1, -UNAME, -Wall, -fsanitize=address, -march=native,
// -g, -std=c17, -pthread, -static. Returns how many arguments it takes
// (1, or 2 for "-I dir"), or 0 if arg is none.
static int c_flag(const char *arg, int has_next) {
    static const char *with_value[] = {"-l", "-L", "-I", "-D", "-U"};
    for (size_t i = 0; i < sizeof with_value / sizeof with_value[0]; i++) {
        size_t n = strlen(with_value[i]);
        if (strncmp(arg, with_value[i], n) == 0) {
            if (arg[n]) return 1;                    // -lm
            return has_next ? 2 : 0;                 // -I dir
        }
    }
    static const char *prefixes[] = {"-W", "-f", "-m", "-g", "-std="};
    for (size_t i = 0; i < sizeof prefixes / sizeof prefixes[0]; i++) {
        if (strncmp(arg, prefixes[i], strlen(prefixes[i])) == 0) return 1;
    }
    if (strcmp(arg, "-pthread") == 0 || strcmp(arg, "-static") == 0) return 1;
    return 0;
}
#line 103 "src/main.c-l"
static void usage(void) {
    fprintf(stderr,
        "usage: clc [option] <file.c-l>\n"
        "  (no option)   write file.c and build the program\n"
        "  -emit-c       only write file.c\n"
        "  -print-c      only print the C code\n"
        "  -emit-h       write file.h: a module, for plain C code (a folder\n"
        "                module: give the folder)\n"
        "  -print-h      only print the .h\n"
        "  -tokens       only print the tokens\n"
        "  -ast          only print the tree\n"
        "  -types        only print every expression with its type\n"
        "  -decls        only print every declared name with its type tree\n"
        "  -expand       only print the file with its macros expanded\n"
        "  -facts        show what clc knows about the platform\n"
        "  -run          build with -O2 and run; arguments after file.c-l\n"
        "                go to the program\n"
        "  -M dir        #import also looks in dir (after the file's folder\n"
        "                and the project root; also CLC_PATH=a:b)\n"
        "  -o path       the program (its C code: path.c), or with -emit-c /\n"
        "                -emit-h the file to write\n"
        "  -checks       slices check their bounds: s[i] or a[lo..hi] outside\n"
        "                them stops the program with file:line\n"
        "  -O0 ... -O3, -Os   optimization for the C compiler\n"
        "  -lm -L dir -I dir -DX=1 -UX -Wall -f... -m... -g -std=... -pthread\n"
        "  -static       passed to the C compiler (before file.c-l)\n");
}
#line 131 "src/main.c-l"
// Adds text to a shell command in '...' quotes, so spaces and special
// characters in file names and arguments are passed as they are.
static void add_quoted(strbuf_t *cmd, const char *text) {
    strbuf_add_str(cmd, "'");
    for (const char *c = text; *c; c++) {
        if (*c == '\'') strbuf_add_str(cmd, "'\\''");   // ' -> '\''
        else strbuf_add(cmd, c, 1);
    }
    strbuf_add_str(cmd, "'");
}
#line 142 "src/main.c-l"
// Runs a shell command. Returns its exit code (or 1 if it didn't exit
// normally, e.g. it crashed).
static int run_command(const strbuf_t *cmd) {
    int status = system(cmd->data);
    if (status == -1) return 1;
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    return 1;
}
#line 151 "src/main.c-l"
// Prints one token per line: line:col KIND text
static void print_tokens(const token_list_t *tokens) {
    for (size_t i = 0; i < tokens->count; i++) {
        const token_t *t = &tokens->items[i];
        printf("%4u:%-3u %-9s %.*s\n", t->line, t->col,
               token_kind_name(t->kind), (int)t->len, t->start);
    }
}
#line 160 "src/main.c-l"
// Writes the C code to out.
static int write_c(FILE *out, const strbuf_t *c) {
    if (c->len == 0) return 1;
    return fwrite(c->data, 1, c->len, out) == c->len;
}
#line 166 "src/main.c-l"
// Returns a new string: path without its ".c-l" ending, or NULL if the
// path does not end with ".c-l".
static char *strip_cl_ext(const char *path) {
    size_t n = strlen(path);
    if (n <= CL_EXT_LEN || strcmp(path + n - CL_EXT_LEN, CL_EXT) != 0) return NULL;

    char *base = malloc(n - CL_EXT_LEN + 1);
    if (!base) return NULL;
    memcpy(base, path, n - CL_EXT_LEN);
    base[n - CL_EXT_LEN] = '\0';
    return base;
}
#line 179 "src/main.c-l"
int main(int argc, char **argv) {
    cl_argv0 = argv[0];
    enum clc_mode mode = MODE_BUILD;
    const char *cl_path = NULL;
    const char *opt = NULL;      // -O2 etc., or NULL
    const char *out_path = NULL; // -o path, or NULL
    char **lib_dirs = NULL;      // -M dir: where #import also looks
    size_t lib_count = 0;
    strbuf_t cflags = {0};       // for the C compiler: " -lm -Wall"
    int prog_args = argc;        // -run: argv[prog_args..] go to the program

    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];

        if (cl_path && mode == MODE_RUN) {
            prog_args = i;       // everything after file.c-l
            break;
        }

        if (strcmp(arg, "-facts") == 0) {
            platform_print(platform());
            return 0;
        }
        if (strcmp(arg, "-run") == 0) {
            mode = MODE_RUN;
        } else if (strcmp(arg, "-O0") == 0 || strcmp(arg, "-O1") == 0 ||
                   strcmp(arg, "-O2") == 0 || strcmp(arg, "-O3") == 0 ||
                   strcmp(arg, "-Os") == 0) {
            opt = arg;
        } else if (strcmp(arg, "-emit-c") == 0) {
            mode = MODE_EMIT_C;
        } else if (strcmp(arg, "-print-c") == 0) {
            mode = MODE_PRINT_C;
        } else if (strcmp(arg, "-emit-h") == 0) {
            mode = MODE_EMIT_H;
        } else if (strcmp(arg, "-print-h") == 0) {
            mode = MODE_PRINT_H;
        } else if (strcmp(arg, "-tokens") == 0) {
            mode = MODE_TOKENS;
        } else if (strcmp(arg, "-ast") == 0) {
            mode = MODE_AST;
        } else if (strcmp(arg, "-expand") == 0) {
            mode = MODE_EXPAND;
        } else if (strcmp(arg, "-types") == 0) {
            mode = MODE_TYPES;
        } else if (strcmp(arg, "-decls") == 0) {
            mode = MODE_DECLS;
        } else if (strcmp(arg, "-checks") == 0) {
            cl_checks = 1;
        } else if (strncmp(arg, "-M", 2) == 0) {    // -M dir: library folder
            const char *dir = arg[2] ? arg + 2 : (i + 1 < argc ? argv[++i] : NULL);
            if (!dir) {
                fprintf(stderr, "clc: -M needs a folder after it\n");
                return 1;
            }
            lib_dirs = realloc(lib_dirs, (lib_count + 1) * sizeof *lib_dirs);
            if (!lib_dirs) return 1;
            lib_dirs[lib_count] = malloc(strlen(dir) + 1);
            if (!lib_dirs[lib_count]) return 1;
            strcpy(lib_dirs[lib_count++], dir);
        } else if (strcmp(arg, "-o") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "clc: -o needs a path after it\n");
                return 1;
            }
            out_path = argv[++i];
        } else if (c_flag(arg, i + 1 < argc)) {
            int n = c_flag(arg, i + 1 < argc);
            for (int k = 0; k < n; k++) {
                strbuf_add_str(&cflags, " ");
                add_quoted(&cflags, argv[i + k]);
            }
            i += n - 1;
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
    int building = mode == MODE_BUILD || mode == MODE_RUN;
    if (out_path && !building && mode != MODE_EMIT_C && mode != MODE_EMIT_H) {
        fprintf(stderr, "clc: -o is for building, -emit-c or -emit-h\n");
        return 1;
    }
    if (cflags.len && !building) {
        fprintf(stderr, "clc: C compiler flags (like -lm) are only used when "
                "building\n");
        return 1;
    }

    char *base = strip_cl_ext(cl_path);
    struct stat st;
    if (!base && stat(cl_path, &st) == 0 && S_ISDIR(st.st_mode)) {
        // a folder module: shapes/ -> shapes(.c, .h)
        size_t n = strlen(cl_path);
        while (n > 1 && cl_path[n - 1] == '/') n--;
        base = malloc(n + 1);
        if (!base) return 1;
        memcpy(base, cl_path, n);
        base[n] = '\0';
    }
    if (!base) {
        fprintf(stderr, "clc: %s: file name must end with .c-l\n", cl_path);
        return 1;
    }

    // -tokens: only this file, without its imports
    if (mode == MODE_TOKENS) {
        cl_file_t *f = file_read(cl_path);
        if (!f) return 1;
        print_tokens(&f->tokens);
        file_free(f);
        free(base);
        return 0;
    }

    // -expand with CLC_NO_EXPAND: the file as it is before expansion
    // (#macro lines are #define lines), to compare the two
    if (mode == MODE_EXPAND && getenv("CLC_NO_EXPAND")) {
        cl_file_t *f = file_read(cl_path);
        if (!f) return 1;
        fputs(file_text(f), stdout);
        file_free(f);
        free(base);
        return 0;
    }

    program_t prog = {0};
    prog.lib_dirs = lib_dirs;                    // (freed with prog)
    prog.lib_count = lib_count;
    prog.names_only = mode == MODE_DECLS;
    if (!load_program(cl_path, &prog, mode != MODE_AST && mode != MODE_TYPES &&
                      mode != MODE_DECLS && mode != MODE_EXPAND)) {
        return 1;
    }
    cl_file_t *root = prog.files[0];          // the file given (not a header
    for (size_t i = 0; i < prog.count && root->is_header; i++) {   // of the slices)
        root = prog.files[i];
    }

    // -ast: the tree of this file (its imports are loaded, so names like
    // bitset.t are known)
    if (mode == MODE_TYPES) {
        print_types(root);
        program_free(&prog);
        free(base);
        return 0;
    }
    // -decls: exit code 2 if a declaration doesn't read back the same
    // (its imports and clc's slice code are checked too, not shown)
    if (mode == MODE_DECLS) {
        int ok = print_decls(root, 1);
        for (size_t i = 0; i < prog.count; i++) {
            const cl_file_t *g = prog.files[i];
            if (g != root && !g->is_header && g->tree && !print_decls(g, 0)) ok = 0;
        }
        if (cl_slices && !print_decls(cl_slices, 0)) ok = 0;
        program_free(&prog);
        free(base);
        return ok ? 0 : 2;
    }
    if (mode == MODE_EXPAND) {
        fputs(file_text(root), stdout);
        program_free(&prog);
        free(base);
        return 0;
    }
    if (mode == MODE_AST) {
        node_print(root->tree, &root->tokens);
        program_free(&prog);
        free(base);
        return 0;
    }

    // -emit-h: the module's .h, for plain C code
    if (mode == MODE_EMIT_H || mode == MODE_PRINT_H) {
        if (!root->module) {
            fprintf(stderr, "%s: error: only a module (a file starting with "
                    "#module x) gets a .h\n", cl_path);
            return 1;
        }
        strbuf_t h = {0};
        int rot = 0;
        cl_file_t **group = root->part_count ? root->parts : &root;
        size_t n = root->part_count ? root->part_count : 1;
        int ok = emit_header(group, n, &h, &rot);
        program_free(&prog);
        if (ok && mode == MODE_PRINT_H) {
            ok = write_c(stdout, &h);
        } else if (ok) {
            size_t len = strlen(base);
            char *h_path = malloc(len + 3);
            if (!h_path) return 1;
            memcpy(h_path, base, len);
            memcpy(h_path + len, ".h", 3);
            if (out_path) {                          // -o x.h
                free(h_path);
                h_path = malloc(strlen(out_path) + 1);
                if (!h_path) return 1;
                strcpy(h_path, out_path);
            }
            FILE *out = fopen(h_path, "wb");
            ok = out && write_c(out, &h);
            if (out && fclose(out) != 0) ok = 0;
            if (!ok) fprintf(stderr, "clc: cannot write %s\n", h_path);
            free(h_path);
        }
        strbuf_free(&h);
        free(base);
        return ok ? 0 : 1;
    }

    // a module has no main: only its C code (-emit-c, for C projects)
    if (root->module && mode != MODE_EMIT_C && mode != MODE_PRINT_C) {
        fprintf(stderr, "%s: error: this file is a module (#module %s), so "
                "it can't be built as a program; import it from another "
                "file (or use -emit-c / -emit-h for a C project)\n", cl_path,
                root->module);
        return 1;
    }

    // _GNU_SOURCE and the like first: C needs them before any #include
    strbuf_t prelude = {0};
    emit_prelude(prog.order, prog.order_count, &prelude);

    strbuf_t body = {0};
    int uses_rotate = 0;
    for (size_t i = 0; i < prog.order_count; i++) {
        cl_file_t *f = prog.order[i];
        // a folder module: all its files together, at its first file
        if (f->part_count && f != f->parts[0]) continue;
        cl_file_t **group = f->part_count ? f->parts : &f;
        size_t n = f->part_count ? f->part_count : 1;
        // -emit-c of a module: C code for a C project (see order.h); the
        // modules it imports: only their declarations
        int library = root->module != NULL;
        int ok = library && !same_module(f, root)
                 ? emit_declarations(group, n, &body, &uses_rotate)
                 : emit_files(group, n, &body, &uses_rotate, library);
        if (!ok) return 1;
    }
    program_free(&prog);

    strbuf_t c = {0};
    if (prelude.len) strbuf_add(&c, prelude.data, prelude.len);
    strbuf_free(&prelude);
    strbuf_add_str(&c, CL_BUILTIN_INCLUDES);     // bool, int32_t, size_t, ...
    if (cl_checks) strbuf_add_str(&c, "#include <stdio.h>\n#include <stdlib.h>\n");   // their messages
    if (uses_rotate) emit_helpers(&c);
    if (body.len) strbuf_add(&c, body.data, body.len);
    strbuf_free(&body);

    if (mode == MODE_PRINT_C) {
        int ok = write_c(stdout, &c);
        strbuf_free(&c);
        free(base);
        return ok ? 0 : 1;
    }

    // foo.c-l -> foo.c and the program foo; with -o out: out.c and out
    // (-emit-c -o x.c: x.c)
    const char *program = out_path ? out_path : base;
    size_t base_len = strlen(program);
    char *c_path = malloc(base_len + 3);
    memcpy(c_path, program, base_len);
    memcpy(c_path + base_len, ".c", 3);
    if (out_path && mode == MODE_EMIT_C) {
        free(c_path);
        c_path = malloc(strlen(out_path) + 1);
        strcpy(c_path, out_path);
    }

    FILE *out = fopen(c_path, "wb");
    int ok = out && write_c(out, &c);
    if (out && fclose(out) != 0) ok = 0;
    if (!ok) {
        fprintf(stderr, "clc: cannot write %s\n", c_path);
        return 1;
    }

    int status = 0;
    if (mode == MODE_BUILD || mode == MODE_RUN) {
        // Run the C compiler: cc [-O2] -o foo foo.c [-lm ...]  (libraries
        // after the C file, where the linker needs them)
        const char *cc = getenv("CC");
        if (!cc || !*cc) cc = "cc";
        if (!opt && mode == MODE_RUN) opt = "-O2";

        strbuf_t cmd = {0};
        strbuf_add_str(&cmd, cc);
        if (opt) {
            strbuf_add_str(&cmd, " ");
            strbuf_add_str(&cmd, opt);
        }
        strbuf_add_str(&cmd, " -o ");
        add_quoted(&cmd, program);
        strbuf_add_str(&cmd, " ");
        add_quoted(&cmd, c_path);
        if (cflags.len) strbuf_add(&cmd, cflags.data, cflags.len);
        status = run_command(&cmd) == 0 ? 0 : 1;
        strbuf_free(&cmd);

        if (status == 0 && mode == MODE_RUN) {
            // ./foo args...  ("./" so the shell doesn't search PATH)
            strbuf_t run = {0};
            if (!strchr(program, '/')) {
                strbuf_add_str(&run, "./");
                strbuf_add_str(&run, program);
                strbuf_t q = {0};
                add_quoted(&q, run.data);
                strbuf_free(&run);
                run = q;
            } else {
                add_quoted(&run, program);
            }
            for (int i = prog_args; i < argc; i++) {
                strbuf_add_str(&run, " ");
                add_quoted(&run, argv[i]);
            }
            fflush(stdout);
            status = run_command(&run);
            strbuf_free(&run);
        }
    }

    free(c_path);
    strbuf_free(&c);
    strbuf_free(&cflags);
    free(base);

    return status;
}
