#pragma once

// Shared by emit.c and defer.c only. Other files use emit.h.

#include "emit.h"
#include "names.h"

// node->flags used by the emitter
enum {
    HAS_ROTATE = 1,   // this node or a node inside it is <<< >>> <<<= >>>=
    NEEDS_CONST = 2,  // C needs a constant here (file level, static, case)
    HAS_DEFER = 4,    // this node or a node inside it is a defer
    HAS_IMPORT = 8,   // this node or a node inside it is an import
    HAS_RETURN_LIST = 16, // ... is a return { ... }  (gets its type)
    HAS_CLIKE = 32,   // ... has c-like types (NODE_CLIKE, see parser.h)
    HAS_ROOM = 64,    // ... is marked by types.c: a field that may take
                      // no room (node_t.room)
};

// Any of these: the node can't simply be copied.
#define NEEDS_REWRITE \
    (HAS_ROTATE | HAS_DEFER | HAS_IMPORT | HAS_RETURN_LIST | HAS_CLIKE | HAS_ROOM)

// How emit_decl writes a declaration.
enum {
    DECL_NO_VALUES = 1,   // without its = values: int *p, n;
    DECL_EXTERN = 2,      // with extern (a .h)
    DECL_NO_INLINE = 4,   // without inline (see INLINE_ONE_COPY)
    DECL_SPLIT = 8,       // each name as its own declaration, also in a
                          // for's first part (see emit_for_decl)
};

typedef struct {
    const cl_file_t *file;
    const char *path;
    const char *src;
    const token_t *toks;
    strbuf_t *out;
    const char *pos;   // everything in src before pos is already written
    char *const *replace; // per token: written instead of it (or NULL)
    node_t *func;      // the function being written, or NULL
    int failed;        // an error was printed

    // Writing a copy of a generic (generics.h): its name is the copy's,
    // its types are written from their trees with T as the version's
    // type.
    const node_t *generic;      // the [T] definition, or NULL
    const instance_t *version;  // the version being written (its rewrites)
    size_t generic_name_tok;    // the function's name token
    const char *generic_name;   // "max__int"

    int no_line_marks;          // a .h for C code: no #line to .c-l files
    const char *hidden;         // per token: 1 = not written (or NULL)
    int inline_way;             // how a function being written that is
                                // inline but not static is written:
} emitter_t;

// emitter_t.inline_way (order.h says when each is used):
enum {
    INLINE_AS_WRITTEN,  // as it is (also: not inline, or static)
    INLINE_STATIC,      // static inline (definition and prototype)
    INLINE_ONE_COPY,    // prototypes without "inline": C makes one normal
                        // copy (for C projects, see emit_header)
};

// Prints "path:line:col: error: msg" at token i (only the first error,
// so one mistake doesn't print a list of follow-up errors).
void emit_error(emitter_t *e, size_t i, const char *msg);

// Writes an internal name: CL_PREFIX then `rest`, e.g. "rotl(" gives
// "cl_<number>_rotl(" (see names.h).
void add_internal(emitter_t *e, const char *rest);

// The text token i is written as, if not its own: a generic copy's name
// or one of its rewrites, or f->replace. NULL: the token as it is.
const char *token_replacement(const emitter_t *e, size_t i);

// The line the output is on after writing token i (a # line can go over
// several lines).
unsigned line_after(const emitter_t *e, size_t i);

// Writes "\n#line <line> "<path>"\n": the next output line is that line.
void add_line_mark(emitter_t *e, unsigned line);

// Writes src from pos up to `to`.
void copy_to(emitter_t *e, const char *to);

// Writes a function's head (tokens first .. end-1) for a prototype,
// without "inline": then C also makes one normal copy of a non-static
// inline function (else nothing links when a call isn't inlined, -O0).
// For INLINE_ONE_COPY.
void copy_head(emitter_t *e, size_t first, size_t end);

// Writes tokens first .. end-1, each with the text before it (a token
// with a replace[] text gets that text instead, e.g. a module name; ""
// also drops the spaces after it, "," ... the spaces before it). Hidden
// tokens (e->hidden) are left out, with the spaces before them.
void copy_tokens(emitter_t *e, size_t first, size_t end);

// The text from pos up to `to`: dropped if it is only spaces, else
// written (comments and line endings are kept, so lines stay right).
void skip_spaces_to(emitter_t *e, const char *to);

// Writes the tokens of n, rewriting what needs rewriting inside it.
void emit_node(emitter_t *e, node_t *n);

// Writes the declaration in tokens first .. end - 1 (in node host: a
// declaration, a function's head): the names with c-like types (a slice,
// a generic struct, T) from their type trees, each as its own
// declaration (int a[..], b;  ->  slice__int a; int b;); plain C is
// copied. opts: DECL_...
void emit_decl(emitter_t *e, node_t *host, size_t first, size_t end, int opts);

// Writes function func's head (up to its body's {).
void emit_head(emitter_t *e, node_t *func, int opts);

// A for whose first part is a declaration C can't write as one
// (for (int s[..] = a, i = 0; ...): a slice and an int): writes
// "{ slice__int s = a; int i = 0; for (;" and returns 1. The caller then
// writes the rest of the for (from the token after the declaration) and
// " }" with emit_for_end. Returns 0 (and writes nothing) for any other
// for.
int emit_for_decl(emitter_t *e, node_t *loop);
void emit_for_end(emitter_t *e, node_t *loop);

// Writes function func's return type (the tokens before its name, without
// static / inline / extern / attributes; a generic copy's with its types)
// to out; with `name` a declaration of that type: "int name". Returns 0
// if it can't tell, e.g. for int (*f(void))(int).
int return_type_text(emitter_t *e, const node_t *func, const char *name,
                     strbuf_t *out);

// --- defer.c ---
// Writes a function that uses defer.
void emit_func_with_defer(emitter_t *e, node_t *func);

// --- generic versions (emit.c), used by order.c ---

// An emitter for file f, writing into out.
void emitter_init(emitter_t *e, const cl_file_t *f, strbuf_t *out);

// Writes version v (from any file): its body, or with prototype 1 only
// its head and a ;. A struct version without its typedef.
void emit_version(emitter_t *e, const instance_t *v, int prototype);

// "typedef struct pair__int pair__int;" for struct version v.
void emit_version_typedef(emitter_t *e, const instance_t *v);

// The name token of a generic's item (the function's name, or the tag).
size_t version_name_tok(const emitter_t *e, const node_t *item);

// Makes e write version v's copy (its name, its rewrites, T as its
// type); e->generic and e->version go back to NULL to stop.
void begin_version(emitter_t *e, const instance_t *v, size_t name_tok);

// Each version is written once in the whole program.
int already_written(const char *name);
void note_written(const char *name);

// Sets the flags emit_node needs on f's nodes. Returns the HAS_ROTATE /
// HAS_DEFER flags found in f.
unsigned emit_mark(cl_file_t *f);
