#include "scanner.h"
#include <string.h>

void file_scanner_init(file_scanner_t *s, FILE *f) {
    s->eof = false;
    s->state = STATE_CODE;
    s->file = f;
    s->buf_len = 0;
    s->cursor = 0;
}

static void refill_buffer(file_scanner_t *s) {
    if (s->eof) return;

    // if cursor moves far, shift buffer
    if (s->cursor > CHUNK_SIZE) {
        unsigned remaining = s->buf_len - s->cursor;
        memmove(s->buffer, s->buffer + s->cursor, remaining);
        s->buf_len = remaining;
        s->cursor = 0;
    }

    unsigned space_left = CHUNK_SIZE * 2 - s->buf_len;
    if (space_left > 0) {
        unsigned n = fread(s->buffer + s->buf_len, 1, space_left, s->file);
        s->buf_len += n;
        if (n < space_left) s->eof = true;
    }
}


token_type_t scanner_next_token(file_scanner_t *s, char **out_lexeme, unsigned *out_lexeme_len) {
    while (true) {
        refill_buffer(s);

        if (s->eof) return TOKEN_EOF;

        char c = s->buffer[s->cursor];
        char next = (s->cursor + 1 < s->buf_len) ? s->buffer[s->cursor + 1] : '\0';

        switch (s->state) {
            case STATE_CODE:
                if (c == '/' && next == '/') {
                    s->state = STATE_LINE_COMMENT;
                    s->cursor += 2;
                    continue;
                }
                if (c == '/' && next == '*') {
                    s->state = STATE_BLOCK_COMMENT;
                    s->cursor += 2;
                    continue;
                }
                if (c == '"') {
                    s->state = STATE_STRING;
                    s->cursor++;
                    continue;
                }
                if (c == '\'') {
                    s->state = STATE_CHAR_LITERAL;
                    s->cursor++;
                    continue;
                }
        }
    }
}
