// Scopes in a module: a local name hides a module name only in its
// block; a module can import another module.
#include <stdio.h>

import outer;

int main(void) {
    printf("%d\n", outer.use());        // 1 + 100 + 5 + 2 + 7 + 7
    return 0;
}
