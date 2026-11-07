// <<< and >>>: rotate left / right.
#include <stdio.h>
#include <stdint.h>

// File level: C needs a constant here.
unsigned top = 0x80000001u <<< 1;                 // 0x00000003
static const uint8_t top8 = (uint8_t)0x01 >>> 1;  // 0x80
int top_signed = 1 <<< 31;                        // signed: INT_MIN

static int calls = 0;
static uint32_t next(void) {
    calls++;
    return 0x12345678u;
}

int main(void) {
    static uint16_t s = (uint16_t)0x8001 <<< 4;   // static: constant too
    uint8_t b = 0x81;
    uint64_t q = 1;
    uint32_t arr[2] = { 1, 1 };
    int i = 0;

    printf("%x %x %x\n", top, top8, s);
    printf("%x %x\n", b <<< 1, b >>> 1);           // 8-bit: 03 c0
    printf("%llx\n", (unsigned long long)(q <<< 63));
    printf("%x %x %x\n", 1u <<< 0, 1u <<< 32, 1u <<< -1);  // -1 = >>> 1

    uint32_t r = next() <<< 8;                      // next() runs once
    printf("%x calls=%d\n", r, calls);

    arr[i++] <<<= 4;                                // i++ runs once
    printf("%x %x i=%d\n", arr[0], arr[1], i);

    uint32_t n = 0xF0u <<< 4 >>> 8;                 // left to right
    uint32_t m = 1u + 1u <<< 1;                     // + first: 2 <<< 1
    printf("%x %x\n", n, m);

    switch (16u) {
    case 1u <<< 4:                                  // case: constant
        printf("case ok\n");
        break;
    }

    // Signed values rotate as the unsigned type of the same size, and
    // come back signed (like C's shifts, signed is allowed).
    int8_t s8 = 0x40;
    short sh = -2;
    char ch = 'A';                                  // 0x41
    printf("%d %d %d\n", -1 <<< 1, 1 <<< 31, -2 >>> 1);
    printf("%d %d %d %d\n", s8 <<< 1, sh >>> 1, ch <<< 4, top_signed);
    sh <<<= 1;
    printf("%d\n", sh);

    uint32_t multi = 1u
                     <<< 31;                        // over two lines
    printf("%x\n", multi);
    return 0;
}
