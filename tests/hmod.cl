// A module with everything a .h shows (clc -print-h, step 18c).
module hmod;

#include <stdint.h>

#define HMOD_MAX 4

typedef uint32_t word;

struct pair { word a, b; };

enum mode { OFF, ON };

[T] struct box { T items[HMOD_MAX]; int count; };

int made = 0;                       // public: extern in the .h
static int hidden = 0;              // private: not in the .h

static {
    int helper(int x) { return x + hidden; }
}

pair make(word a, word b) { made++; return (pair){a, helper((int)a) > 0 ? b : a}; }

[T] void put([T]box *b, T x) { b->items[b->count++] = x; }

int fill([int]box *b) {
    put(b, 1);
    return b->count;
}
