// defer: runs when its { } block is left, last defer first.
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

static int value = 0;

static void say(const char *s) {
    printf("%s\n", s);
}

// return x: x is read first, then the defers run
static int read_then_clear(void) {
    defer value = 0;
    value = 42;
    return value;
}

static void order(void) {
    defer say("order: 1st defer, runs last");
    defer say("order: 2nd defer, runs first");
    say("order: body");
}

static void nested(void) {
    defer say("nested: outer");
    {
        defer say("nested: inner");
        say("nested: in block");
    }
    say("nested: after block");
}

static void void_return(int early) {
    defer say("void_return: defer");
    if (early) {
        say("void_return: early");
        return;
    }
    say("void_return: late");
}

static void loops(void) {
    for (int i = 0; i < 4; i++) {
        defer printf("loop end %d\n", i);
        if (i == 1) continue;
        if (i == 3) break;
        printf("loop body %d\n", i);
    }

    int n = 0;
    while (1) {
        defer n++;
        if (n == 2) break;
    }
    printf("while: n = %d\n", n);
}

static void with_switch(int x) {
    switch (x) {
    case 1: {
        defer say("switch: case 1 defer");
        say("switch: case 1");
        break;
    }
    default:
        say("switch: default");
    }
}

static int heap(void) {
    int *p = malloc(sizeof *p);
    defer free(p);
    *p = 7;
    return *p * 2;                   // read before free(p)
}

static uint8_t rot(void) {
    uint8_t x = 0x81;
    defer {
        defer say("rot: defer inside defer");
        say("rot: defer block");
    }
    return x <<< 1;                  // rotate works with defer too
}

int main(void) {
    int r = read_then_clear();
    printf("read_then_clear: %d, value now %d\n", r, value);
    order();
    nested();
    void_return(1);
    void_return(0);
    loops();
    with_switch(1);
    with_switch(2);
    printf("heap: %d\n", heap());
    printf("rot: %x\n", rot());
    return 0;
}
