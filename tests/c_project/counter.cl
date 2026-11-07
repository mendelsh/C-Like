// A c-like module used from plain C (main.c), with counter.h from clc.
module counter;

typedef struct {
    int n;
} t;

int total = 0;                          // public: extern int ... in counter.h

static int step(int x) { return x * 10; }   // private: not in counter.h

void add(t *c, int x) {
    c->n += step(x);
    total += x;
    c.n <<<= 0;                         // c-like inside, plain C outside
}
