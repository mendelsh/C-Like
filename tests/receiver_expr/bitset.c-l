module bitset;

#include <stdint.h>

typedef uint64_t t;

t all = 0;                              // every bit ever set

void set(t *bs, int pos) {
    *bs |= (t)1 << pos;
    all |= (t)1 << pos;
}

int count(t bs) {
    int n = 0;
    for (int i = 0; i < 64; i++) {
        if (bs >> i & 1) n++;
    }
    return n;
}

t with(t bs, int pos) {
    bs.set(pos);
    return bs;
}
