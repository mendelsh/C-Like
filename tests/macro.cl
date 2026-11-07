#include <stdio.h>

// one-line body
#macro MAX(a, b)
    ((a) > (b) ? (a) : (b))
#endmacro

// many lines, with // comments inside (they must not eat the next line)
#macro SWAP(type, x, y)   // swaps two values
    do {
        type tmp = (x);   // keep x
        (x) = (y);
        (y) = tmp;
    } while (0)
#endmacro

/* a block comment
   #macro NOT_A_MACRO
   is ignored */

// "//" inside a string is not a comment
#macro SAY(name)
    printf("// hi %s\n", name)
#endmacro

#macro EMPTY
#endmacro

int main(void) {
    int a = 1, b = 2;
    SWAP(int, a, b);
    printf("%d %d\n", a, b);
    printf("%d\n", MAX(3, 7));
    SAY("there");
    EMPTY
    return 0;
}
