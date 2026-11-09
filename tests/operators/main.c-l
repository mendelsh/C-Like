// $ operators: a module function with 2 parameters is used as  a $f b,
// with 1 parameter as  $f a. The module comes from the type of a.
#include <stdio.h>

import bitset;

int main(void) {
    bitset.t b = 0;
    b = b $with 3;                          // with(b, 3)
    b = b $with 1 $with 5;                  // with(with(b, 1), 5)
    b $add 7;                               // add(&b, 7): void, as a statement
    printf("%d %d\n", $lsb b, b.count());   // 1 4

    // $has is on the level of +, left to right: (b $has 5) + 10
    printf("%d %d\n", b $has 5 + 10, b $has 2);         // 11 0

    // prefix first: ($inv b) $with 1
    bitset.t c = $inv b $with 1;
    printf("%d\n", c.count());              // 64 - 4 + 1 = 61

    bitset.t *p = &b;
    p $add 9;                               // add(p, 9)
    printf("%d %d\n", $lsb p, b.count());   // lsb(*p): 1 5

    bitset.t arr[2] = { 0, 0 };
    arr[1] $add 4;                          // add(&(arr[1]), 4)
    printf("%d\n", $lsb arr[1]);            // 4

    printf("%d %d\n", (b $with 0).count(), $lsb (b $with 0));   // 6 0
    printf("%d\n", bitset.twice(0, 10).count());                // 2
    return 0;
}
