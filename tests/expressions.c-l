// C expressions the parser must group correctly.
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>

typedef struct { int x, y; } point_t;

int main(void) {
    int a = 2, b = 3, c = 4;
    int r = a + b * c;                        // a + (b * c)
    int s = (a + b) * c;                      // paren kept as a node
    int t = a < b ? a : b;                    // ternary
    uint64_t one = (uint64_t)1 << 40;         // header type in a cast
    size_t n = sizeof(point_t) + sizeof a;    // sizeof type / value
    point_t p = { .y = 7, .x = 1 };           // designated items
    point_t *pp = &p;
    int *arr = (int[]){ 10, 20, 30 };         // compound literal
    int m = -arr[1] + pp->x * p.y;            // prefix, index, members
    int k = (a = 5, a + 1);                   // comma operator
    a += b <<= 1;                             // right to left
    const char *kind = _Generic(one, uint64_t: "u64", default: "other");
    printf("%d %d %d %" PRIu64 " %zu %d %d %s %d\n",
           r, s, t, one, n, m, k, kind, a);
    return 0;
}
