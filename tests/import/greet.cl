#include <stdio.h>

import bits;                             // also imported by main.cl

int greet_count = 0;

void greet(const char *name) {
    defer greet_count++;
    printf("hello, %s (%x)\n", name, rotate_word(0x10u));
}
