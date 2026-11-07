// [point]pair written out and T = point worked out must be ONE version
// (pair__point), or the two would be different C structs.
#include <stdio.h>
struct point { int x, y; };
[T] struct pair { T a, b; };
[T] T first_of([T]pair *p) { return p.a; }
int main(void) {
    [point]pair pp = { { 1, 2 }, { 3, 4 } };
    point f = first_of(&pp);           // T = point, worked out
    printf("%d\n", f.x);
    return 0;
}
