// Receivers: a module function called like a method on a variable of
// that module's type. & and * are added as needed.
#include <stdio.h>

import bitset;
import vec as _;

struct ops {
    int (*run)(int);                    // a normal C function pointer field
};

static int twice(int x) {
    return x * 2;
}

int main(void) {
    bitset.t b = 0;
    b.set(3);                           // set(&b, 3)
    b.set(5);

    bitset.t *p = &b;
    p.set(7);                           // set(p, 7)
    p->set(9);                          // -> is the same as .

    bitset.t **pp = &p;
    pp.set(11);                         // set(*pp, 11)

    int n = b.count();                  // count(b)
    int m = p.count();                  // count(*p)
    int k = pp.count();                 // count(**pp)
    bitset.t c = b.with(1);             // with(b, 1)

    t v = { 3, 4 };                     // vec.t, imported as _
    struct ops o = { twice };

    printf("%llx %d %d %d %d\n", (unsigned long long)b, n, m, k, c.count());
    printf("%d %d %d\n", v.len2(), o.run(21), bitset.all_count());

    c.clear();
    printf("%d\n", c.count());
    return 0;
}
