// static { } blocks: private in a module, static in C.
#include <stdio.h>

import counter as _;

// counter has a private helper and total too: no clash with these
static int helper(int x) { return x + 1; }
int total = 7;

static {
    int calls = 0;
    [T] T biggest(T a, T b) { calls++; return a > b ? a : b; }
}

int main(void) {
    t c = {0};
    c.add(2);
    c.add(3);
    printf("%d %d %d %d\n", c.get(), all(), helper(total), biggest(4, 9));
    long big = biggest(5L, 2L);
    printf("%ld %d\n", big, calls);
    return 0;
}
