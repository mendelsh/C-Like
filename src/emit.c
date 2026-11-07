#include "emit.h"

void emit_c(const char *src, const token_list_t *tokens, strbuf_t *out) {
    const char *pos = src;   // everything before pos is already written

    for (size_t i = 0; i < tokens->count; i++) {
        const token_t *t = &tokens->items[i];

        strbuf_add(out, pos, (size_t)(t->start - pos));   // text before
        strbuf_add(out, t->start, t->len);                // the token
        pos = t->start + t->len;
    }
    // The last token is TOK_EOF, which sits at the very end of src, so
    // the text after the last real token was written by the loop too.
}
