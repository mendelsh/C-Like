// Using the bitset module: bitset.name for everything at its top level.
#include <stdio.h>

import bitset;

int main(void) {
    bitset.t b = 0;
    bitset.set(&b, 3);
    b = bitset.with(b, 5);
    printf("%llx %d %d %d\n", (unsigned long long)b, bitset.count(b),
           bitset.set_calls(), bitset.twice(21));

    struct pair p = { b, 1 };              // struct tags: no prefix (yet)
    printf("%llx %d\n", (unsigned long long)bitset.first(p), p.with);

    printf("%zu %llx\n", sizeof(bitset.t),
           (unsigned long long)bitset.spin((bitset.t)1 << 63));

    // C code can call it on purpose by its C name:
    printf("%d\n", cl_module_bitset_count(b));
    return 0;
}
