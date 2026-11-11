#include "ctypes.h"

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "platform.h"

const ctype_t UNKNOWN_TYPE = {T_UNKNOWN, NULL, 0, 0, NULL, 0, NULL, 0, 0, 0};

static ctype_t make(base_t b) {
    ctype_t t = UNKNOWN_TYPE;
    t.base = b;
    return t;
}

// ------------------------------------------------------------------
// Built-in type words
// ------------------------------------------------------------------

static const char *builtin_words[] = {
    "void", "char", "short", "int", "long", "float", "double",
    "signed", "unsigned", "_Bool", "bool",
};

static const char *qualifier_words[] = {
    "const", "volatile", "restrict", "__restrict", "static", "extern",
    "register", "auto", "inline", "__inline", "_Thread_local",
    "thread_local", "constexpr", "_Noreturn", "__extension__", "typedef",
};

static int word_in(const token_t *t, const char *const *list, size_t n) {
    if (t->kind != TOK_NAME) return 0;
    for (size_t i = 0; i < n; i++) {
        if (tok_is(t, list[i])) return 1;
    }
    return 0;
}

int is_builtin_word(const token_t *t) {
    return word_in(t, builtin_words, sizeof builtin_words / sizeof builtin_words[0]);
}

// The words of a built-in type, counted.
typedef struct {
    int is_unsigned, is_signed, shorts, longs;
    int has_int, has_char, has_float, has_double, has_void, has_bool;
    int words;
} words_t;

static void count_word(words_t *w, const char *s, size_t n) {
#define IS(word) (n == sizeof(word) - 1 && memcmp(s, word, n) == 0)
    if (IS("unsigned")) w->is_unsigned = 1;
    else if (IS("signed")) w->is_signed = 1;
    else if (IS("short")) w->shorts++;
    else if (IS("long")) w->longs++;
    else if (IS("int")) w->has_int = 1;
    else if (IS("char")) w->has_char = 1;
    else if (IS("float")) w->has_float = 1;
    else if (IS("double")) w->has_double = 1;
    else if (IS("void")) w->has_void = 1;
    else if (IS("_Bool") || IS("bool")) w->has_bool = 1;
    else return;
#undef IS
    w->words++;
}

static base_t base_of(const words_t *w) {
    if (!w->words) return T_UNKNOWN;
    if (w->has_void) return T_VOID;
    if (w->has_bool) return T_BOOL;
    if (w->has_char) {
        return w->is_unsigned ? T_UCHAR : w->is_signed ? T_SCHAR : T_CHAR;
    }
    if (w->has_float) return T_FLOAT;
    if (w->has_double) return w->longs ? T_LDOUBLE : T_DOUBLE;
    if (w->shorts) return w->is_unsigned ? T_USHORT : T_SHORT;
    if (w->longs == 1) return w->is_unsigned ? T_ULONG : T_LONG;
    if (w->longs >= 2) return w->is_unsigned ? T_ULLONG : T_LLONG;
    return w->is_unsigned ? T_UINT : T_INT;      // int, signed, unsigned
}

ctype_t builtin_type(const token_t *toks, size_t first, size_t end) {
    words_t w = {0};
    for (size_t i = first; i < end; i++) {
        const token_t *t = &toks[i];
        if (is_builtin_word(t)) {
            count_word(&w, t->start, t->len);
        } else if (!word_in(t, qualifier_words,
                            sizeof qualifier_words / sizeof qualifier_words[0])) {
            break;
        }
    }
    return make(base_of(&w));
}

// "long unsigned int" (from the platform facts) -> T_ULONG
static base_t base_from_text(const char *s) {
    words_t w = {0};
    while (*s) {
        while (*s == ' ') s++;
        size_t n = strcspn(s, " ");
        count_word(&w, s, n);
        s += n;
    }
    return base_of(&w);
}

// ------------------------------------------------------------------
// Standard types
// ------------------------------------------------------------------

static ctype_t std_by_index(int i);

ctype_t std_type_of(std_type_t t) {
    return std_by_index((int)t);
}

static ctype_t std_by_index(int i) {
    const platform_t *p = platform();
    if (!p->known) return UNKNOWN_TYPE;
    ctype_t t = make(base_from_text(p->std[i]));
    t.name = std_type_name((std_type_t)i);
    t.name_len = strlen(t.name);
    return t;
}

ctype_t std_type(const token_t *t) {
    if (t->kind != TOK_NAME) return UNKNOWN_TYPE;
    for (int i = 0; i < STD_COUNT; i++) {
        if (tok_is(t, std_type_name((std_type_t)i))) return std_by_index(i);
    }
    return UNKNOWN_TYPE;
}

// ------------------------------------------------------------------
// Sizes
// ------------------------------------------------------------------

int base_size(base_t b) {
    const platform_t *p = platform();
    switch (b) {
    case T_BOOL: case T_CHAR: case T_SCHAR: case T_UCHAR:
        return 1;
    default:
        break;
    }
    if (!p->known) return 0;
    switch (b) {
    case T_SHORT: case T_USHORT:  return p->size_short;
    case T_INT: case T_UINT:      return p->size_int;
    case T_LONG: case T_ULONG:    return p->size_long;
    case T_LLONG: case T_ULLONG:  return p->size_long_long;
    case T_FLOAT:                 return p->size_float;
    case T_DOUBLE:                return p->size_double;
    case T_LDOUBLE:               return p->size_long_double;
    default:                      return 0;
    }
}

int base_signed(base_t b) {
    switch (b) {
    case T_CHAR:  return platform()->char_signed;
    case T_SCHAR: case T_SHORT: case T_INT: case T_LONG: case T_LLONG:
        return 1;
    default:
        return 0;
    }
}

// ------------------------------------------------------------------
// Literals
// ------------------------------------------------------------------

// Does value fit in integer type b? 1 yes, 0 no, -1 not known (no size).
static int fits(base_t b, unsigned long long value) {
    int size = base_size(b);
    if (!size) return -1;
    int bits = size * 8;
    unsigned long long max;
    if (base_signed(b)) max = (1ULL << (bits - 1)) - 1;
    else max = bits >= 64 ? ULLONG_MAX : (1ULL << bits) - 1;
    return value <= max;
}

// String and char prefixes: L u U u8
static ctype_t prefixed(const token_t *t, ctype_t plain) {
    if (t->start[0] == 'L') return std_by_index(STD_WCHAR_T);
    if (t->start[0] == 'u' && t->start[1] == '8') return make(T_CHAR);
    if (t->start[0] == 'u') return std_by_index(STD_CHAR16_T);
    if (t->start[0] == 'U') return std_by_index(STD_CHAR32_T);
    return plain;
}

ctype_t literal_type(const token_t *t) {
    if (t->kind == TOK_STRING) {             // "hi" is a char array: char *
        ctype_t s = prefixed(t, make(T_CHAR));
        if (s.base == T_UNKNOWN) return s;
        s.depth = 1;
        s.arrays = 1;
        s.is_const = 1;                      // its slice: const char[..]
        return s;
    }
    if (t->kind == TOK_CHAR) return prefixed(t, make(T_INT));   // 'a' is int
    if (t->kind != TOK_NUMBER) return UNKNOWN_TYPE;

    char text[80];
    if (t->len >= sizeof text) return UNKNOWN_TYPE;
    memcpy(text, t->start, t->len);
    text[t->len] = '\0';

    int hex = text[0] == '0' && (text[1] == 'x' || text[1] == 'X');
    int bin = text[0] == '0' && (text[1] == 'b' || text[1] == 'B');

    // A floating number: 1.5  1e3  .5f  0x1p4
    if (hex ? strpbrk(text, "pP") != NULL
            : (!bin && strpbrk(text, ".eE") != NULL)) {
        char last = text[t->len - 1];
        if (last == 'f' || last == 'F') return make(T_FLOAT);
        if (last == 'l' || last == 'L') return make(T_LDOUBLE);
        return make(T_DOUBLE);
    }

    // An integer: digits, then a suffix of u / l / ll in any order.
    size_t end = t->len;
    int is_u = 0, longs = 0;
    while (end > 0 && strchr("uUlL", text[end - 1])) {
        char c = text[--end];
        if (c == 'u' || c == 'U') is_u = 1;
        else longs++;
    }
    text[end] = '\0';

    unsigned long long value = 0;
    errno = 0;
    if (bin) {
        for (const char *c = text + 2; *c; c++) {
            if (value >> 63) return UNKNOWN_TYPE;          // too big
            value = value * 2 + (unsigned long long)(*c - '0');
        }
    } else {
        char *rest;
        value = strtoull(text, &rest, 0);
        if (errno == ERANGE || *rest) return UNKNOWN_TYPE;
    }
    int decimal = !hex && !bin && !(text[0] == '0' && text[1]);

    // C's list of types to try, in order (C11 6.4.4.1): the first that
    // fits. Decimal numbers without u never become unsigned.
    base_t list[6];
    size_t n = 0;
    if (is_u) {
        if (longs == 0) list[n++] = T_UINT;
        if (longs <= 1) list[n++] = T_ULONG;
        list[n++] = T_ULLONG;
    } else {
        if (longs == 0) {
            list[n++] = T_INT;
            if (!decimal) list[n++] = T_UINT;
        }
        if (longs <= 1) {
            list[n++] = T_LONG;
            if (!decimal) list[n++] = T_ULONG;
        }
        list[n++] = T_LLONG;
        if (!decimal) list[n++] = T_ULLONG;
    }
    for (size_t i = 0; i < n; i++) {
        int f = fits(list[i], value);
        if (f < 0) {
            // no platform facts: only small numbers are sure (int is at
            // least 16 bits everywhere)
            return list[i] == T_INT && value <= 32767 ? make(T_INT) : UNKNOWN_TYPE;
        }
        if (f) return make(list[i]);
    }
    return UNKNOWN_TYPE;                     // too big for any type
}

static const char *base_names_for_c(base_t b);

int number_fits(const token_t *t, int negative, base_t b) {
    int to_float = b == T_FLOAT || b == T_DOUBLE || b == T_LDOUBLE;
    if (!to_float && !(b >= T_BOOL && b <= T_ULLONG)) return 0;
    if (t->kind == TOK_CHAR) return 1;          // 'a': small, fits anything
    if (t->kind != TOK_NUMBER) return 0;

    ctype_t natural = literal_type(t);
    int is_float = natural.base == T_FLOAT || natural.base == T_DOUBLE ||
                   natural.base == T_LDOUBLE;
    if (to_float) return 1;
    if (is_float) return 0;                      // 2.5 into an integer

    // the integer's value
    char text[80];
    if (t->len >= sizeof text) return -1;
    memcpy(text, t->start, t->len);
    text[t->len] = '\0';
    size_t end = t->len;
    while (end > 0 && strchr("uUlL", text[end - 1])) end--;
    text[end] = '\0';
    unsigned long long value = 0;
    if (text[0] == '0' && (text[1] == 'b' || text[1] == 'B')) {
        for (const char *c = text + 2; *c; c++) value = value * 2 + (unsigned long long)(*c - '0');
    } else {
        errno = 0;
        value = strtoull(text, NULL, 0);
        if (errno == ERANGE) return 0;
    }

    if (!negative) return fits(b, value);
    if (value == 0) return 1;                    // -0
    if (!base_signed(b)) return 0;               // -1 into unsigned
    int size = base_size(b);
    if (!size) return -1;
    return value - 1 <= (1ULL << (size * 8 - 1)) - 1;   // down to -max-1
}

const char *base_c_name(base_t b) {
    return b == T_BOOL ? "_Bool" : base_names_for_c(b);
}

// ------------------------------------------------------------------
// Names for people
// ------------------------------------------------------------------

static const char *base_names[] = {
    "?", "void", "bool",
    "char", "signed char", "unsigned char",
    "short", "unsigned short", "int", "unsigned int",
    "long", "unsigned long", "long long", "unsigned long long",
    "float", "double", "long double",
    "", "",
};

static const char *base_names_for_c(base_t b) {
    return base_names[b];
}

void type_text(ctype_t t, strbuf_t *out) {
    if (t.args && t.file == cl_slices && t.arg_count == 1) {   // int[..]
        type_text(t.args[0], out);
        strbuf_add_str(out, "[..]");
        if (t.depth) strbuf_add_str(out, " ");
        for (int i = 0; i < t.depth; i++) strbuf_add_str(out, "*");
        return;
    }
    if (t.args) {                                    // [int, char *]record
        strbuf_add_str(out, "[");
        for (size_t i = 0; i < t.arg_count; i++) {
            if (i) strbuf_add_str(out, ", ");
            type_text(t.args[i], out);
        }
        strbuf_add_str(out, "]");
        const token_t *n = &t.file->tokens.items[t.tok];
        strbuf_add(out, n->start, n->len);
        if (t.depth) strbuf_add_str(out, " ");
        for (int i = 0; i < t.depth; i++) strbuf_add_str(out, "*");
        return;
    }
    if (t.name) {
        strbuf_add(out, t.name, t.name_len);         // uint64_t, FILE
    } else if (t.base == T_NAMED) {
        const token_t *toks = t.file->tokens.items;
        const token_t *n = &toks[t.tok];
        // struct tag: say "struct point"
        if (t.tok > 0 && toks[t.tok - 1].kind == TOK_NAME &&
            (tok_is(&toks[t.tok - 1], "struct") || tok_is(&toks[t.tok - 1], "union") ||
             tok_is(&toks[t.tok - 1], "enum"))) {
            strbuf_add(out, toks[t.tok - 1].start, toks[t.tok - 1].len);
            strbuf_add_str(out, " ");
        }
        if (t.file->module) {                        // bitset.t
            strbuf_add_str(out, t.file->module);
            strbuf_add_str(out, ".");
        }
        strbuf_add(out, n->start, n->len);
    } else {
        strbuf_add_str(out, base_names[t.base]);
    }
    if (t.depth) strbuf_add_str(out, " ");
    for (int i = 0; i < t.depth; i++) strbuf_add_str(out, "*");
}
