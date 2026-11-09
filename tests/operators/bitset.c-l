module bitset;

#include <stdint.h>

typedef uint64_t t;

t with(t bs, int pos) {                 // a $with b: returns a new set
    return bs | (t)1 << pos;
}

void add(t *bs, int pos) {              // a $add b: void, changes a
    *bs |= (t)1 << pos;
}

int has(t bs, int pos) {
    return (int)(bs >> pos & 1);
}

int lsb(t bs) {                         // $lsb a: lowest set bit, -1 if none
    for (int i = 0; i < 64; i++) {
        if (bs >> i & 1) return i;
    }
    return -1;
}

t inv(t bs) {                           // $inv a
    return ~bs;
}

int count(t bs) {
    int n = 0;
    for (int i = 0; i < 64; i++) {
        if (bs >> i & 1) n++;
    }
    return n;
}

// Operators inside the module too ( ) because $with and + are one level).
t twice(t bs, int pos) {
    return bs $with pos $with (pos + 1);
}
