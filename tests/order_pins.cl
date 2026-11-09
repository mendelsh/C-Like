// # lines that stay where they are written (step 18a fix): #pragma,
// #undef, and a #define of a name defined before. Code still sorts
// inside the parts between them.
#include <stdio.h>

#define SIZE 2
struct small { int a[SIZE]; };

static int first(void) { return later(1); }   // later is far below

#pragma pack(push, 1)
struct packed { char c; int i; };
#pragma pack(pop)

struct normal { char c; int i; };

#undef SIZE
#define SIZE 5
struct big { int a[SIZE]; };

int main(void) {
    printf("%zu %zu %zu %zu\n", sizeof(struct small), sizeof(struct packed),
           sizeof(struct normal), sizeof(struct big));
    printf("%d %d\n", later(3), first());
    return 0;
}

static int later(int n) { return n * SIZE; }
