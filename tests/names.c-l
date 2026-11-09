// Your names can't collide with the names the compiler adds: these all
// collided before the compiler's names got a random number.
#include <stdio.h>

#define CL_ROT_(x) ((x) * 100)                     // was a helper macro name

static unsigned cl_rotl(unsigned x) { return x + 1; }   // was a helper

static int count(int cl_defer_ret_) {               // was defer's variable
    defer printf("defer ran\n");
    return cl_defer_ret_ + 1;
}

int main(void) {
    unsigned a = 0x80000000u <<< 1;
    printf("%u %u %d %d\n", a, cl_rotl(a), CL_ROT_(2), count(41));
    return 0;
}
