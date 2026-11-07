// struct / union / enum names work without the word struct.
#include <stdio.h>
#include <stdlib.h>

struct point { int x, y; };
union num { int i; float f; };
enum color { RED, GREEN, BLUE };

struct node;                            // a forward declaration: node works
struct node {
    int value;
    node *next;                         // the struct can use its own name
};

struct timer { int ticks; };
struct timer timer;                     // a variable named like its struct:
                                        // plain C, so no typedef for timer
typedef struct pair pair;               // written by hand: still fine
struct pair { int a, b; };

static int len(node *n) {
    int k = 0;
    for (; n; n = n.next) k++;
    return k;
}

int main(void) {
    point p = { 1, 2 };
    point *pp = &p;
    num u;
    u.i = 7;
    color c = GREEN;
    node b = { 2, NULL }, a = { 1, &b };
    pair pr = { 3, 4 };
    timer.ticks = 5;
    struct point q = { 9, 9 };          // the C way still works
    printf("%d %d %d %d %d %d %d %d\n", pp.x, p.y, u.i, c, len(&a),
           pr.a + pr.b, timer.ticks, q.x);
    {
        struct local { int v; };        // in a block too
        local l = { 6 };
        printf("%d\n", l.v);
    }
    return 0;
}
