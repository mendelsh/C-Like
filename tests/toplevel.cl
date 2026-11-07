// Top-level code the parser must get right: only real function
// definitions become "function" in the tree.
#include <stdio.h>

typedef struct {
    int x, y;
} point_t;

struct node { int value; struct node *next; };

enum color { RED, GREEN, BLUE };

int numbers[] = { 1, 2, 3 };
int *ptr = (int[]){ 4, 5 };          // { after ) but not a function

int add(int a, int b);               // only a declaration

int add(int a, int b) {
    return a + b;
}

static void say(const char *s) __attribute__((unused));

__attribute__((unused)) static void say(const char *s) {
    if (s) {
        printf("%s\n", s);
    }
}

int main(void) {
    point_t p = { 1, 2 };
    say("hi");
    printf("%d %d %d\n", add(p.x, p.y), numbers[2], ptr[1]);
    return 0;
}
