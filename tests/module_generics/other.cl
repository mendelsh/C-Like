module other;

import list as _;                       // t, push, sum without "list."

int total(void) {
    [int]t x = { 0 };                   // the same version as in main.cl
    push(&x, 2);
    x.push(3);
    int s = x.sum();
    x.clear();
    return s;
}
