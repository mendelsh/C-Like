module bitset;

#include <stdint.h>
#include <stdio.h>

typedef uint64_t t;                     // outside: bitset.t

static int calls = 0;                   // a module global

void set(t *bs, int pos) {
    calls++;
    *bs |= (t)1 << pos;
}

// Uses its own names without the prefix.
t with(t bs, int pos) {
    set(&bs, pos);
    return bs;
}

int count(t bs) {
    int n = 0;
    for (int i = 0; i < 64; i++) {
        if (bs >> i & 1) n++;
    }
    return n;
}

int set_calls(void) {
    return calls;
}

// A parameter named like a module function hides it here.
int twice(int set) {
    return set * 2;
}

// Field names like module names are not renamed; the type t is.
struct pair {
    t set;
    int with;
};

t first(struct pair p) {
    return p.set;
}

// defer and <<< inside a module, returning a module type.
t spin(t bs) {
    defer printf("spin done\n");
    return bs <<< 1;
}
