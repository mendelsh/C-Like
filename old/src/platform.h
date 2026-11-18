#pragma once

// Facts about the target platform that C leaves open: how big int and
// long are, whether char is signed, what uint64_t or size_t really is.
//
// clc never guesses them: it asks the C compiler (gcc / clang list their
// built-in facts with  cc -dM -E). The answer is cached per compiler in
// ~/.cache/clc/ (or $CLC_CACHE), so it is asked once; later builds read
// a small file. If the compiler changes (a new version), it is asked
// again.
//
// MSVC can't be asked this way; its facts are fixed and known (64-bit
// Windows), so they are built in.

// The standard type names whose meaning the compiler tells us.
typedef enum {
    STD_SIZE_T, STD_PTRDIFF_T, STD_WCHAR_T, STD_INTMAX_T, STD_UINTMAX_T,
    STD_INTPTR_T, STD_UINTPTR_T,
    STD_INT8_T, STD_INT16_T, STD_INT32_T, STD_INT64_T,
    STD_UINT8_T, STD_UINT16_T, STD_UINT32_T, STD_UINT64_T,
    STD_CHAR16_T, STD_CHAR32_T,
    STD_COUNT
} std_type_t;

typedef struct {
    int known;               // 0: no C compiler found, nothing is known
    int fresh;               // 1 if the compiler was asked just now
    int msvc;                // 1 for MSVC (cl): can't be asked like gcc
    char *compiler;          // full path of the C compiler, or NULL
    char *key;               // names this compiler (path, size, time)
    const char *source;      // where the facts came from (for -facts)
    int char_signed;         // 1 if plain char is signed
    int size_short;          // sizes in bytes
    int size_int;
    int size_long;
    int size_long_long;
    int size_pointer;
    int size_float;
    int size_double;
    int size_long_double;
    char *std[STD_COUNT];    // e.g. std[STD_UINT64_T] = "long unsigned int"
} platform_t;

// The facts for the C compiler clc uses (CC, or "cc"). Loaded the first
// time, then the same pointer every time.
const platform_t *platform(void);

// The cache folder ($CLC_CACHE, $XDG_CACHE_HOME/clc or ~/.cache/clc),
// created if needed. A new string, or NULL if there is none.
char *cache_dir(void);

// A short number for a text (FNV-1a), for cache file names.
unsigned long long text_hash(const char *s);

// The name of a standard type: "uint64_t" for STD_UINT64_T.
const char *std_type_name(std_type_t t);

// Prints the facts (clc -facts).
void platform_print(const platform_t *p);
