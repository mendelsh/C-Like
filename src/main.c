// clc — the c-like compiler
//
// For now it only checks its arguments. Later steps make it read a .cl
// file, write a .c file, and run the C compiler on it.

#include <stdio.h>

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: clc <file.cl>\n");
        return 1;
    }

    printf("clc: would compile %s\n", argv[1]);
    return 0;
}
