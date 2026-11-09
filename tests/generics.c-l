// Generic functions: [T] in front; [int]max picks a version (16e:
// always written; working out T by itself comes in 16f).
#include <stdio.h>
#include <stdint.h>

[T] T max(T a, T b) {
    return a > b ? a : b;
}

[T] void swap(T *a, T *b) {
    T tmp = *a;
    *a = *b;
    *b = tmp;
}

[T] T sum3(T a, T b, T c) {
    defer printf("sum3 done\n");        // defer in a generic
    return a + b + c;
}

[A, B] B add_as(A a, B b) {             // two types
    return (B)a + b;
}

[T] T rot(T x) {
    return x <<< 1;                     // rotate in a generic
}

struct point { int x, y; };             // declared after the generics

int main(void) {
    int i = [int]max(3, 7);
    double d = [double]max(2.5, 1.5);
    uint64_t big = [uint64_t]max(1, 2);
    printf("%d %g %llu\n", i, d, (unsigned long long)big);

    point p = { 1, 2 }, q = { 3, 4 };
    [point]swap(&p, &q);                // with a struct
    printf("%d %d\n", p.x, q.x);

    printf("%d\n", [int]sum3(1, 2, 3));
    printf("%g\n", [int, double]add_as(1, 0.5));
    printf("%x\n", [unsigned]rot(0x80000001u));

    int arr[2] = { [1] = [int]max(4, 9) };   // next to a designator
    printf("%d\n", arr[1]);
    return 0;
}
