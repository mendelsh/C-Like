module list;

#include <stdlib.h>

[T] struct t {
    T *items;
    size_t count, cap;
};

[T] void push([T]t *l, T x) {
    if (l.count == l.cap) {
        l.cap = l.cap ? l.cap * 2 : 4;
        l.items = realloc(l.items, l.cap * sizeof(T));
    }
    l.items[l.count++] = x;
}

[T] T get([T]t *l, size_t i) {
    return l.items[i];
}

[T] T sum([T]t *l) {
    T s = 0;
    for (size_t i = 0; i < l.count; i++) s += l.items[i];
    return s;
}

[T] void clear([T]t *l) {
    free(l.items);
    l.items = NULL;
    l.count = l.cap = 0;
}
