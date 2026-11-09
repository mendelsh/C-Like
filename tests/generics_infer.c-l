// Generic functions work out T from the arguments: max(a, b).
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>

[T] T max(T a, T b) { return a > b ? a : b; }
[T] void swap(T *a, T *b) { T t = *a; *a = *b; *b = t; }
[T] T first(T *items, size_t n) { (void)n; return items[0]; }
[A, B] B add_as(A a, B b) { return (B)a + b; }

struct point { int x, y; };
static int sum(int a, int b) { return a + b; }

int main(void) {
    int i = 3, j = 7;
    uint64_t big = 5;
    size_t n = 4;
    unsigned long ul = 9;
    double d = 1.5;
    point p = { 1, 2 }, q = { 3, 4 };
    int arr[3] = { 8, 9, 10 };

    printf("%d\n", max(i, j));                              // T = int
    printf("%llu\n", (unsigned long long)max(big, 0));      // 0 adapts
    printf("%zu\n", max(n, ul));        // size_t, unsigned long: one C type
    printf("%g\n", max(1, 2.5));        // numbers alone: C's common type
    printf("%g\n", max(d, 2));          // 2 adapts to double
    swap(&p, &q);                       // T *a with point * -> T = point
    printf("%d %d\n", p.x, q.x);
    printf("%d\n", first(arr, 3));      // an array is a pointer: T = int
    printf("%g\n", add_as(i, d));       // A = int, B = double
    printf("%d\n", max(sum(1, 2), j));  // a call's type
    printf("%d\n", max(i + 1, j - 5));  // expressions
    printf("%d\n", max(-1, i));         // -1 adapts to int
    printf("%c\n", max('a', 'z'));      // 'a' is an int in C
    return 0;
}
