// Generics from modules: list.t, list.push(...), and receivers on them.
#include <stdio.h>

import list;
import other;

struct point { int x, y; };

int main(void) {
    [int]list.t nums = { 0 };
    for (int i = 1; i <= 3; i++) list.push(&nums, i);   // T worked out
    [int]list.push(&nums, 10);                           // T written
    nums.push(20);                      // a receiver: push(&nums, 20)
    nums $push 30;                      // an operator: push(&nums, 30)
    printf("%d %zu %d\n", nums.sum(), nums.count, nums.get(3));
    nums.clear();

    [double]list.t ds = { 0 };
    ds.push(0.5);                       // 0.5: T = double from ds
    ds.push(2);                         // 2 adapts to double
    printf("%g\n", ds.sum());
    ds.clear();

    [point]list.t pts = { 0 };          // a struct from this file
    point p = { 1, 2 };
    pts.push(p);
    printf("%d\n", pts.get(0).y);
    pts.clear();

    printf("%d\n", other.total());
    return 0;
}
