// Generics using generics.
#include <stdio.h>
#include <stdlib.h>

[T] T max(T a, T b) { return a > b ? a : b; }
[T] T max3(T a, T b, T c) { return max(max(a, b), c); }   // T worked out

[T] struct pair { T a, b; };
[T] T bigger([T]pair *p) { return [T]max(p.a, p.b); }     // a generic struct

[T] struct list {
    T *items;
    size_t count, cap;
};

[T] void push([T]list *l, T x) {
    if (l.count == l.cap) {
        l.cap = l.cap ? l.cap * 2 : 4;
        l.items = realloc(l.items, l.cap * sizeof(T));
    }
    l.items[l.count++] = x;
}

[T] T sum([T]list *l) {
    T s = 0;
    for (size_t i = 0; i < l.count; i++) s += l.items[i];
    return s;
}

[T] struct node {
    T value;
    [T]pair range;                      // a generic struct in a generic struct
};

[T] T fact(T n) {
    return n <= 1 ? 1 : n * [T]fact(n - 1);   // recursion
}

int main(void) {
    printf("%d %g\n", max3(3, 9, 4), max3(1.5, 0.5, 2.5));

    [int]pair p = { 4, 11 };
    printf("%d\n", [int]bigger(&p));

    [int]list nums = { 0 };
    for (int i = 1; i <= 4; i++) [int]push(&nums, i);
    printf("%d %zu\n", [int]sum(&nums), nums.count);

    [double]list ds = { 0 };
    [double]push(&ds, 0.25);
    [double]push(&ds, 0.5);
    printf("%g\n", [double]sum(&ds));

    [long]node nd = { 7, { 1, 2 } };
    printf("%ld %ld\n", nd.value, nd.range.b);

    printf("%d\n", [int]fact(5));
    free(nums.items);
    free(ds.items);
    return 0;
}
