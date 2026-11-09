// System headers: clc learns their types through the C compiler (cc -E).
// Function names alone show ?; macros (errno, true, UINT64_MAX) are not
// learned yet. Types depend on the platform (64-bit Linux, glibc).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include <time.h>
#include <errno.h>
#include <stdint.h>
#include <stdbool.h>
#include <wchar.h>

int main(void) {
    char buf[8] = "hi";
    (void)strlen(buf);
    (void)sqrt(2.0);
    (void)sqrtf(2.0f);
    (void)malloc(4);
    (void)fopen("x", "r");
    (void)stdout;
    (void)toupper('a');
    (void)time(NULL);
    (void)errno;
    (void)abs(-3);
    (void)labs(-3);
    (void)strtoull("1", NULL, 10);
    (void)UINT64_MAX;
    (void)true;
    (void)wcslen(L"x");
    (void)getchar();
    (void)atof("1");
    return 0;
}
