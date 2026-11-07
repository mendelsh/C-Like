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
};

// Any of these: the node can't simply be copied.
#define NEEDS_REWRITE (HAS_ROTATE | HAS_DEFER | HAS_IMPORT)

typedef struct {
    const char *path;
    const char *src;
    const token_t *toks;
    strbuf_t *out;
    const char *pos;   // everything in src before pos is already written
    char *const *replace; // per token: written instead of it (or NULL)
    node_t *func;      // the function being written (for defer), or NULL
    int failed;        // an error was printed
} emitter_t;

// Prints "path:line:col: error: msg" at token i (only the first error,
// so one mistake doesn't print a list of follow-up errors).
void emit_error(emitter_t *e, size_t i, const char *msg);

// Writes an internal name: CL_PREFIX then `rest`, e.g. "rotl(" gives
// "cl_<number>_rotl(" (see names.h).
void add_internal(emitter_t *e, const char *rest);

// Writes src from pos up to `to`.
void copy_to(emitter_t *e, const char *to);

// Writes tokens first .. end-1, each with the text before it (a token
// with a replace[] text gets that text instead, e.g. a module name; ""
// also drops the spaces after it, "," ... the spaces before it).
void copy_tokens(emitter_t *e, size_t first, size_t end);

// The text from pos up to `to`: dropped if it is only spaces, else
// written (comments and line endings are kept, so lines stay right).
void skip_spaces_to(emitter_t *e, const char *to);

// Writes the tokens of n, rewriting what needs rewriting inside it.
void emit_node(emitter_t *e, node_t *n);

// --- defer.c ---
// Writes a function that uses defer.
void emit_func_with_defer(emitter_t *e, node_t *func);
