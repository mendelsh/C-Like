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

// A version of a generic used in a file: [int]max, [int]pair, int[..]
// (generics.c).
typedef struct {
    const struct cl_file_t *owner;  // the file with the generic's text
    const struct node_t *def;  // the generic ([T] T max ...)
    const struct type_t **args;  // its types, as trees (typetree.h)
    size_t type_count;
    char *name;            // the C copy's name: max__int
    size_t first_item;     // the top-level item that first uses it

    // Rewrites only in this version's copy: what a token is written as
    // (a call of another generic in the body: max__int here, max__double
    // in another).
    size_t *map_tok;
    char **map_text;
    size_t map_count;
    size_t map_cap;
    int expanded;          // what its copy needs is made (generic_expand)
} instance_t;

// A call of a generic inside another generic's body, with its types in
// terms of that one's type names: max(a, b) with T a, b. In each
// version's copy token tok is written as the version's name; with
// `open`, the name, then open, then the token's own text (a receiver:
// push__int + "(&" + x).
typedef struct {
    const node_t *outer;   // the generic whose body has the call
    size_t tok;
    const node_t *target;  // the generic called
    const struct cl_file_t *target_owner;   // ... and its file
    const struct type_t **types;  // its types (trees), like T, T *, int
    size_t type_count;
    char *open;            // or NULL
    char *lead;            // written before the version's name, or NULL
                           // (l = , for a receiver call written back)
} inner_use_t;

// A text with types in it, put into a generic's copies: before (or
// after) token tok's own text, with its types (in terms of the generic's
// type names) as each version has them: (T[]) is (int[]). In `text`,
// CL_TYPE_MARK and a letter ('a' + k) stand for types[k].
#define CL_TYPE_MARK '\x02'
typedef struct {
    const node_t *outer;   // the generic whose body has the token
    size_t tok;
    int after;             // after the token's text (else before it)
    char *text;
    const struct type_t **types;
    size_t type_count;
} inner_text_t;

// A receiver call inside a generic on a value whose type is one of the
// generic's type names (h.alloc.grow(p) with alloc an A *): which module's
// function it is depends on the version (generic_expand).
typedef struct {
    const node_t *outer;   // the generic
    const node_t *call;    // x.name(...)
    const struct type_t *xt;   // x's type, with the generic's type names
} inner_recv_t;

// One .c-l file and everything made from it.
typedef struct cl_file_t {
    char *path;          // the path used in messages and #line
    char *real_path;     // full path, to see if two imports are one file
    char *source;        // the file as read
    strbuf_t code;       // after #macro ... #endmacro (see text())
    token_list_t tokens;
    node_t *tree;        // NULL until parsed
    int done;            // 1 once the file and its imports are loaded
    int marked;          // its nodes have the emitter's flags (emit_mark)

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
    char *c_prefix;      // #import c (as x): "c" (or "x"), else NULL
    char *c_global;      // per token (or NULL): 1 if it was c.name, C's
                         // own global name (module names don't hide it)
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
    inner_use_t *inner;            // uses of generics inside generics
    size_t inner_count;
    size_t inner_cap;
    inner_text_t *inner_texts;     // texts with types inside generics
    size_t inner_text_count;
    size_t inner_text_cap;
    inner_recv_t *inner_recvs;     // receivers on a T inside generics
    size_t inner_recv_count;
    size_t inner_recv_cap;
} cl_file_t;

// The files of f's module: all files of a folder module (part_of(f, k)
// for k < part_count(f)), or just f.
size_t part_count(const cl_file_t *f);
cl_file_t *part_of(const cl_file_t *f, size_t k);

// Are a and b files of the same module (or the same file)?
int same_module(const cl_file_t *a, const cl_file_t *b);

// Headers every .c-l file has without #include (like C23's bool and
// alignof): the C output starts with them, and clc knows their names
// (bool, int32_t, size_t, NULL, alignof, ...).
#define CL_BUILTIN_INCLUDES \
    "#include <stdbool.h>\n#include <stdint.h>\n#include <stddef.h>\n" \
    "#include <stdalign.h>\n"
#define CL_BUILTIN_HEADER_COUNT 4
extern const char *const cl_builtin_headers[CL_BUILTIN_HEADER_COUNT];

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
    char *home;          // clc's folder with std/ in it (or NULL): a
                         // #import std/x is std/x.c-l there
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

// The path of the clc program (main sets it from argv[0]; the system's
// own answer is used where there is one). Used to find std/.
extern const char *cl_argv0;
