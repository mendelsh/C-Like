// helper module for the error tests: generics
module glist;

[T] struct t {
    T *items;
    int count;
};

[T] void push([T]t *l, T x) {
    l.items[l.count++] = x;
}
