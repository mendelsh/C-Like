// . on pointers: p.x is p->x when p is a pointer.
#include <stdio.h>
#include <stdlib.h>

import shape;

typedef struct node {
    int value;
    struct node *next;
} node_t;

typedef node_t *list;                   // a typedef with a * in it

struct point {
    int x, y;
};

static int sum(list l) {
    int s = 0;
    for (; l; l = l.next) s += l.value; // l->next, l->value
    return s;
}

int main(void) {
    struct point pt = { 1, 2 };
    struct point *pp = &pt;
    pp.x = 10;                          // pp->x = 10
    printf("%d %d\n", pp.x, pt.y);      // 10 2

    node_t c = { 3, NULL }, b = { 2, &c }, a = { 1, &b };
    node_t *n = &a;
    printf("%d %d\n", n.next.value, n.next.next.value);   // 2 3
    printf("%d\n", sum(&a));            // 6

    node_t *arr[1] = { &a };
    printf("%d\n", arr[0].value);       // arr[0]->value: 1

    shape.t s = { 3, 4 };
    shape.t *sp = &s;
    printf("%d %d\n", sp.w, sp.area()); // a module type: 3 12

    FILE *f = stdout;                   // a type from a header: still a pointer
    fprintf(f, "%s\n", n->next ? "-> still works" : "?");
    return 0;
}
