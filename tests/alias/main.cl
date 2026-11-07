// import ... as bs: a shorter name.  import ... as _: no prefix at all.
#include <stdio.h>

import bitset as bs;
import vec as _;

static int sum(int make) {            // a parameter hides vec's make here
    return make + 1;
}

int main(void) {
    bs.t b = 0;
    bs.set(&b, 4);

    t v = make(3, 4);                 // vec.t and vec.make, no prefix
    printf("%llx %d %d %zu\n", (unsigned long long)b, len2(v), sum(1),
           sizeof(t));
    return 0;
}
