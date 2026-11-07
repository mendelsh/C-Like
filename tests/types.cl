// clc -types: the type of every expression (64-bit Linux / macOS).
#include <stdint.h>
#include <stdio.h>

typedef unsigned long u64;
struct point { int x, y; };
enum color { RED, GREEN };

static point make(void);

void f(void) {
    // literals: C's rules (the first type the value fits in)
    (void)42;
    (void)2147483648;               // too big for int: long
    (void)0xFFFFFFFF;               // hex: unsigned int fits
    (void)10u;
    (void)10ul;
    (void)10ll;
    (void)077;
    (void)1.5;
    (void)1.5f;
    (void)'a';                      // a char literal is int in C
    (void)L'a';
    (void)"hi";

    // declared types
    unsigned char uc = 0;
    long double ld = 0;
    const char *s = "x";
    uint64_t big = 0;               // standard: from the platform facts
    size_t n = sizeof big;
    u64 mine = 0;
    point p = make();
    point *pp = &p;
    color c = RED;
    FILE *out = stdout;             // a header type: unknown, but a pointer
    int arr[3] = { 0 };

    (void)uc; (void)ld; (void)s[0]; (void)big; (void)n; (void)mine;
    (void)pp.x; (void)c; (void)out; (void)arr[1]; (void)*pp;
    (void)(uint8_t)1;               // a cast
    (void)(n + 1);                  // an operator: size_t (see types_ops.cl)
}
