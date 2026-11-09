// Receivers on expressions: the compiler works out the expression's type.
#include <stdio.h>

import bitset;

struct holder {
    bitset.t bits;
    int n;
};

typedef struct {
    bitset.t a, b;
} pair_t;

static bitset.t make(int pos) {         // a function in this file
    bitset.t x = 0;
    x.set(pos);
    return x;
}

int main(void) {
    bitset.t b = 0;
    b.set(0);
    printf("%d\n", b.with(1).with(2).count());          // chain: 3

    bitset.t arr[2] = { 0, 0 };
    arr[1].set(2);                                      // set(&(arr[1]), 2)
    arr[1].set(3);
    printf("%d %d\n", arr[0].count(), arr[1].count());  // 0 2

    struct holder h = { 0, 0 };
    struct holder *hp = &h;
    h.bits.set(4);                                      // a struct field
    hp->bits.set(5);
    printf("%d\n", h.bits.count());                     // 2

    pair_t pr = { 0, 0 };
    pr.b.set(6);                                        // a typedef's field
    printf("%d %d\n", pr.a.count(), pr.b.count());      // 0 1

    printf("%d %d\n", make(7).count(), bitset.with(b, 8).count());  // 1 2

    bitset.t *p = &b;
    (*p).set(9);
    p[0].set(10);
    printf("%d\n", b.count());                          // 3

    printf("%d %d\n", ((bitset.t)7).count(), (b <<< 1).count());    // 3 3

    int flag = 1;
    bitset.t c = 0;
    printf("%d\n", (flag ? b : c).count());             // 3

    c.set(b.count());                                   // receiver in an argument
    printf("%llx\n", (unsigned long long)c);            // 8

    printf("%d\n", bitset.all.count());                 // a module global: 11
    return 0;
}
