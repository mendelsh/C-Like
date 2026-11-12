#pragma once

#include <stddef.h>

#include "lexer.h"
#include "parser.h"
#include "util.h"

// Loading .c-l files: the file you give clc, and every file it imports.
//
//     #import bitset   reads bitset.c-l from the same folder as the file
//                      with the import line. If bitset.c-l starts with
//                      #module bitset its names are used as bitset.x
//                      (see module.h). If there is no bitset.c-l but a
//                      folder bitset/, all .c-l files in it are the module
//                      bitset (each starts with #module bitset). They are
//                      loaded together and see each other's names.
//
//     #include "x.h"   x.h (next to the file) is read only to learn its
//                      types; if clc can't read it, it is skipped quietly
//                      (the C compiler still reads it normally).
//
// Each file is loaded once, even if several files import it. A file's
// code goes into the C output after the code of the files it imports,
// so their declarations come first. An import cycle (a imports b, b
// imports a) is an error.

struct type_t;

// A version of a generic function used in a file: [int]max (generics.c).
typedef struct {
    const struct cl_file_t *owner;  // the file with the generic's text
    const struct node_t *def;  // the generic ([T] T max ...)
    const struct type_t **args;  // its types, as trees (typetree.h)
    char **types;          // the C text of each type: "int", "char *"
    size_t type_count;
    char *name;            // the C copy's name: max__int
    size_t first_item;     // the top-level item that first uses it

    // Rewrites only in this version's copy: a use of another generic in
    // the body ([T]pair -> pair__int here, pair__double in another).
    size_t *map_tok;
    char **map_text;
    size_t map_count;
    size_t map_cap;
    int expanded;          // its inner uses are done (generic_expand)
} instance_t;

// A replacement text: the token is not written, but unlike "" the spaces
// after it stay (int a[..] = ...: the [..] goes, "a = ..." stays).
#define CL_GONE "\x01"

// A token's C text for slices (int a[..] -> slice__int a): written into
// f->replace at the end (after types.c, which reads the tokens as
// written). A "static " (static { }) or typedef before the token stays.
typedef struct {
    size_t tok;
    char *text;
} slice_use_t;

// A function pointer type used as a generic's type: void (*)(int) is
// written as the typedef fn__void_of_int, so T in a copy is one word.
typedef struct {
    char *name;            // fn__void_of_int
    char *text;            // void (*)(int)
    size_t first_item;     // the top-level item that first uses it
} fn_type_t;

// A use of a generic inside another generic's body, written in terms of
// its type names: [T]pair, [T]max(...), max(a, b) with T a, b.
typedef struct {
    const node_t *outer;   // the generic whose body has the use
    size_t first, last;    // the tokens to rewrite in each version's copy
    int name_on_first;     // the version's name goes on the first token
                           // (else the last), the rest become ""
    const node_t *target;  // the generic used
    const struct cl_file_t *target_owner;   // ... and its file
    const struct type_t **types;  // its types (trees), like T, T *, int
    size_t type_count;
    char *suffix;          // written right after the version's name, or
                           // NULL (a receiver: "(&x" for x.push(5))
} inner_use_t;

// One .c-l file and everything made from it.
typedef struct cl_file_t {
    char *path;          // the path used in messages and #line
    char *real_path;     // full path, to see if two imports are one file
    char *source;        // the file as read
    strbuf_t code;       // after #macro ... #endmacro (see text())
    token_list_t tokens;
    node_t *tree;        // NULL until parsed
    int done;            // 1 once the file and its imports are loaded

    // Modules (module.c):
    char *module;        // "bitset" if the file starts with #module bitset
    char *c_module;      // its part of C names: "bitset", or the path
                         // from the project root / -M folder: net/http ->
                         // "net_http" (cl_module_net_http_get)
    size_t *top;         // its top-level names (token indices)
    int *top_is_type;    // for each: 1 if it's a typedef name
    int *top_is_private; // for each: 1 if static (only for this file)
    token_t *macros;     // its #define names (a token for each name, in
                         // the # line's text); module names too
    int *macro_private;  // for each: 1 if inside static { }
    size_t *macro_line;  // for each: its #define token
    size_t macro_count;
    size_t macro_cap;
    size_t top_count;
    size_t top_cap;
    char **replace;      // per token: write this instead (NULL: as-is)
    char *hidden;        // per token: 1 = not written to C (a parameter's
                         // default value: int b = 2), or NULL for none

    // The modules this file imports: imp_modules[i] is used here as
    // imp_prefixes[i].name, or with no prefix if imp_prefixes[i] is NULL
    // (#import x as _).
    struct cl_file_t **imp_modules;
    char **imp_prefixes;
    size_t imp_count;
    size_t imp_cap;

    // C headers: #include "x.h" lines are read too, only to learn their
    // types (typedefs, structs, functions, globals); they stay #include
    // lines in the C output.
    int is_header;                 // this file is such a header
    struct cl_file_t **headers;    // the headers this file sees (also the
    size_t header_count;           // ones they include), each once
    size_t header_cap;

    // "typedef struct point point;" lines for the top-level structs and
    // unions (tags.c), written before all types (order.c), so a pointer
    // to any of them works anywhere.
    strbuf_t tag_forward;

    // A module made of a folder (#import bitset with bitset/a.c-l,
    // bitset/b.c-l): every file of it has the same list of all its files.
    // NULL / 0 for a module (or C file) of one file.
    struct cl_file_t **parts;
    size_t part_count;
    int owns_parts;                // the first file frees the list

    instance_t *instances;         // generic versions used in this file
    size_t instance_count;
    size_t instance_cap;
    slice_use_t *slice_uses;       // int[..] types (generics.c)
    size_t slice_use_count;
    size_t slice_use_cap;
    fn_type_t *fn_types;           // function pointer types of versions
    size_t fn_type_count;
    size_t fn_type_cap;
    inner_use_t *inner;            // uses of generics inside generics
    size_t inner_count;
    size_t inner_cap;
} cl_file_t;

// The files of f's module: all files of a folder module (part_of(f, k)
// for k < part_count(f)), or just f.
size_t part_count(const cl_file_t *f);
cl_file_t *part_of(const cl_file_t *f, size_t k);

// Are a and b files of the same module (or the same file)?
int same_module(const cl_file_t *a, const cl_file_t *b);

// Headers every .c-l file has without #include (like C23's bool): the C
// output starts with them, and clc knows their names (bool, int32_t,
// size_t, NULL, ...).
#define CL_BUILTIN_INCLUDES \
    "#include <stdbool.h>\n#include <stdint.h>\n#include <stddef.h>\n"
extern const char *const cl_builtin_headers[3];

// Slices (int[..]): clc's c-like code with [T] struct slice and its
// helpers (slice_of, slice_part; slice_at with -checks), loaded by
// load_program. Its versions go into the C output like any generic's.
#define CL_SLICE_PATH "<clc slices>"
extern cl_file_t *cl_slices;

// -checks: slices check their bounds (a bad index stops the program
// with file:line). Set before load_program.
extern int cl_checks;

// The file ending of c-like files (not .cl: that is OpenCL's).
#define CL_EXT ".c-l"
#define CL_EXT_LEN 4

// The code the tokens point into (never NULL, "" for an empty file).
const char *file_text(const cl_file_t *f);

// Reads one file: #macro, then the lexer. No parsing, no imports.
// Returns NULL on error (after printing it).
cl_file_t *file_read(const char *path);

void file_free(cl_file_t *f);

typedef struct {
    cl_file_t **files;   // every file, in the order they were started
    size_t count;
    size_t cap;
    cl_file_t **order;   // the order for the C output: each file after
    size_t order_count;  // the files it imports
    size_t order_cap;
    int methods;         // see load_program
    int names_only;      // stop after the module renames: no generics,
                         // receivers or slices (clc -decls; set before
                         // load_program)
    char **lib_dirs;     // -M folders, then CLC_PATH's (new strings; set
    size_t lib_count;    // the -M ones before load_program)
    char *root_dir;      // the project root: the folder of the file given
    char *root_real;     // to clc (as given, and its full path)
} program_t;

// Loads path and everything it imports (and they import ...): reads,
// lexes and parses each file, and works out the module names. path can
// also be a module folder (all its files: prog->files[0] is the first).
// prog->files[0] is the file at path.
// Returns 1 on success. On error prints "path:line:col: error: ..." and
// returns 0.
// methods: 1 to also rewrite receivers and $ operators (receiver.c); 0
// for clc -ast, which only shows how the code is parsed.
int load_program(const char *path, program_t *prog, int methods);

void program_free(program_t *prog);
