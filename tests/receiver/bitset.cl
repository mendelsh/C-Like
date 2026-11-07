module bitset;

#include <stdint.h>

typedef uint64_t t;

static t all = 0;                       // a module global

void set(t *bs, int pos) {
    *bs |= (t)1 << pos;
    all |= (t)1 << pos;
}

void clear(t *bs) {
    *bs = 0;
}

int count(t bs) {
    int n = 0;
    for (int i = 0; i < 64; i++) {
        if (bs >> i & 1) n++;
    }
    return n;
}

// Methods inside the module too: bs.set(pos) is set(&bs, pos).
t with(t bs, int pos) {
    bs.set(pos);
    return bs;
}

int all_count(void) {
    return all.count();                 // a module global as receiver
}
