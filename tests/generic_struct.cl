// Generic structs: [K, V] struct record { ... }; [int, char *]record is a
// type, usable anywhere a type can be.
#include <stdio.h>
#include <stdbool.h>

[K, V] struct record {
    K key;
    V value;
    bool alive;
};

[T] struct pair {
    T a, b;
};

typedef [int, char *]record name_rec;   // a name for one version

struct holder {
    [double]pair point;                 // inside another struct
};

static void show([int, char *]record *r) {          // a parameter
    printf("%d %s %d\n", r.key, r.value, r.alive);  // . on a pointer
}

[int]pair g = { 1, 2 };                 // a global

int main(void) {
    [int, char *]record r = { 3, "hello", true };
    show(&r);
    name_rec n = { 4, "world", false };
    show(&n);                           // the same C type
    struct holder h = { { 1.5, 2.5 } };
    printf("%g %g\n", h.point.a, h.point.b);
    printf("%zu\n", sizeof([int]pair));
    [int]pair *gp = &g;
    printf("%d\n", gp.b);
    printf("%d\n", ([int]pair){ 7, 8 }.a);          // a compound literal
    [char, double]record c = { 'x', 0.5, true };    // another version
    printf("%c %g\n", c.key, c.value);
    return 0;
}
