// Every kind of statement the parser knows.
#include <stdio.h>
#include <stddef.h>

typedef int (*op_t)(int, int);

static int sum(int a, int b) { return a + b; }

int main(void) {
    op_t op = sum;                       // typedef from this file
    size_t n = 3;                        // name name   -> declaration
    FILE *out = stdout;                  // name * name -> declaration
    int total = 0, i;

    for (i = 0; i < (int)n; i++) total = op(total, i);
    for (int k = 0; k < 2; k++) {
        total += k;
    }
    for (;;) break;

    while (total > 100) total /= 2;

    do {
        total++;
    } while (total < 10);

    if (total == 10) {
        fprintf(out, "ten\n");
    } else if (total > 10) {
        fprintf(out, "more\n");
    } else
        fprintf(out, "less\n");

    switch (total) {
    case 10:
        fprintf(out, "case 10\n");
        break;
    default:
        fprintf(out, "default\n");
    }

    if (total)
        goto done;
    ;
    fprintf(out, "skipped\n");
done:
    fprintf(out, "done %d\n", total);
    return 0;
}
