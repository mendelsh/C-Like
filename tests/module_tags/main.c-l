// struct / enum names and enum constants in modules get the prefix too.
#include <stdio.h>

import geo;
import geo as _;                        // the same module without prefix
import other;

int main(void) {
    geo.shape s = geo.make(geo.SQUARE, 3);
    shape c = make(CIRCLE, 2);          // geo's, through "as _"
    other.shape o = { 4 };
    printf("%d %d %d %d\n", s.area(), c.area(), geo.TRIANGLE, other.CIRCLE);
    printf("%d %zu\n", o.sides, sizeof(geo.kind));
    return 0;
}
