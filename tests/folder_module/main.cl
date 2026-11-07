// A module made of a folder: shapes/area.cl, list.cl and types.cl are all
// "module shapes;" and see each other's names.
#include <stdio.h>

import shapes;

// shapes has a private square(); this one is ours
static int square(int x) { return x * x * 100; }

int main(void) {
    [shapes.t]shapes.list l = {0};
    shapes.push(&l, shapes.circle(2));
    shapes.push(&l, shapes.square_of(3));
    shapes.t one = shapes.circle(1);
    printf("%g %g %d\n", shapes.total(&l), one.area(), l.count);
    printf("%d %d\n", shapes.how_many(), square(2));
    return 0;
}
