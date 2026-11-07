// helper module for the static (private) error tests
module priv;

typedef int t;

static {
    int helper(int x) { return x; }
    int bump(t x) { return x + 1; }
    [T] T same(T x) { return x; }
}

static int hidden = 3;
int open_one(t x) { return x; }
