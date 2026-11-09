// A module with private parts: everything in static { } (and anything
// written with static) is only for this file.
module counter;

typedef struct {
    int n;
} t;

static {
    int total = 0;                    // shared by all counters
    int helper(int x) { return x * 10; }
    [T] T twice(T x) { return x + x; }
    struct secret { int v; };
}

static int bumps = 0;                 // static alone is private too

void add(t *c, int x) {
    c->n += helper(x);
    total += x;
    bumps++;
}

int get(t c) { return c.n + twice(0); }
int all(void) { return total * 100 + bumps; }
