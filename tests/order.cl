// The C order (step 18a): code can use what is written further down.
#include <stdio.h>

// a struct that holds a later struct by value, and one with a later enum
struct line { point a, b; };
struct bag { int items[COUNT_MAX]; };
enum { COUNT_MAX = 3 };
struct point { int x, y; };

// structs that point at each other
struct tree { forest *kids; int n; };
struct forest { tree *first; };

// a typedef used above where it is written
struct box { meters w; };
typedef double meters;

// variables: p uses x (written later), a and b use each other
int *p = &x;
int x = 42;
void *a = &b;
void *b = &a;

#ifdef ORDER_DEBUG
static void dump(void) { printf("debug\n"); }
#else
static void dump(void) { printf("no debug %d\n", twice(1)); }
#endif

int main(void) {
    struct line l = {{1, 2}, {3, 4}};
    struct bag g = {{5, 6, 7}};
    tree t = {0, 2};
    forest f = {&t};
    struct box bx = {1.5};
    dump();
    printf("%d %d %d %d %g\n", l.b.x, g.items[2], twice(*p), f.first->n, bx.w);
    printf("%d %d\n", a == (void *)&b, b == (void *)&a);
    return 0;
}

int twice(int n) { return n * 2; }
