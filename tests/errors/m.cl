// helper module for the error tests
module m;

#include <stdint.h>

typedef uint64_t t;
typedef struct {
    int size;
} box;

int only = 1;
int twice(int x) { return x * 2; }
void deep(t **pp) { (void)pp; }
int none(void) { return 0; }
int size(box b) { return b.size; }
int get(t x) { return (int)x; }
t with(t bs, int pos) { return bs | (t)1 << pos; }
void add(t *bs, int pos) { *bs |= (t)1 << pos; }
int lsb(t bs) { return (int)bs; }
int set(void) { return 1; }
