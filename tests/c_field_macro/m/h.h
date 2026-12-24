// Fields declared through function-like macros, as C libraries do.
#ifndef H_H
#define H_H
#if defined(_MSC_VER) && !defined(__clang__)
#define ALIGNED(a, t) __declspec(align(a)) t
#elif defined(__GNUC__)
#define ALIGNED(a, t) t __attribute__((aligned(a)))
#else
#define ALIGNED(a, t) t
#endif
#define POINTER_TO(t) t *
#define SIZED(n, t) t                            /* (MSVC's align takes only a number) */

typedef unsigned int flag_t;
typedef struct Thing {
    ALIGNED(4, flag_t) flag;
    struct { ALIGNED(8, double) x; } in;
    POINTER_TO(const char) name;
    ALIGNED(4, float) v[3];
    SIZED(sizeof(void *), struct Thing *) next;
} Thing;
#endif
