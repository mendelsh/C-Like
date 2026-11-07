// import: greet.cl and bits.cl are put into the same C file, before
// this file. bits.cl is imported twice (here and by greet.cl) but is
// only put in once.
#include <stdio.h>

import greet;
import bits;

int main(void) {
    word_t w = rotate_word(1u);          // type and function from bits.cl
    greet("import");                     // function from greet.cl
    printf("%x %d\n", w, greet_count);
    return 0;
}
