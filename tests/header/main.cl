// #include "..." headers: clc learns their types (see main.types).
#include <stdio.h>
#include "geom.h"
#include "weird.h"                      // clc can't read it: skipped

int vec_count = 0;

vec vec_add(vec a, vec b) {
    vec r = { a.x + b.x, a.y + b.y };
    vec_count++;
    return r;
}

real vec_len2(vec v) {
    return v.x * v.x + v.y * v.y;
}

int main(void) {
    vec a = { 1, 2 }, b = { 3, 4 };
    small_id id = 7;
    vec c = vec_add(a, b);                  // before printf: C doesn't say in
    printf("%g %g %d\n", c.x, vec_len2(a), vec_count);   // which order
                                            // arguments run
    printf("%d %d\n", id + AXIS_Y, weird_table[0]);
    return 0;
}
