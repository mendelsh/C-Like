// clc -types for operators: C's arithmetic rules (64-bit Linux / macOS).
// Checked against gcc's own answers with _Generic (see 16a3 in plan.cl).
#include <stdint.h>
#include <stddef.h>

typedef unsigned long u64;

void f(void) {
    char c = 0; signed char sc = 0; unsigned char uc = 0;
    short s = 0; unsigned short us = 0;
    int i = 0; unsigned u = 0; long l = 0; unsigned long ul = 0;
    long long ll = 0; unsigned long long ull = 0;
    float fl = 0; double d = 0; long double ld = 0;
    _Bool b = 0;
    uint8_t u8 = 0; int16_t i16 = 0; uint32_t u32 = 0; int64_t i64 = 0;
    size_t n = 0; u64 mine = 0;
    int *p = 0, *q = 0;
    const char *str = "";

    (void)(c + c);
    (void)(uc + uc);
    (void)(sc * s);
    (void)(us - us);
    (void)(b + b);
    (void)(i + u);
    (void)(i + l);
    (void)(u + l);
    (void)(u + ul);
    (void)(l + ul);
    (void)(ll + ul);
    (void)(ull + ll);
    (void)(i + fl);
    (void)(fl + d);
    (void)(d + ld);
    (void)(u8 + u8);
    (void)(i16 * 2);
    (void)(u32 + 1);
    (void)(u32 + 1L);
    (void)(i64 / 2);
    (void)(n + 1);
    (void)(n * i);
    (void)(mine | 1);
    (void)(i % 3);
    (void)(u & 0xFF);
    (void)(s << 2);
    (void)(ul >> i);
    (void)(c < uc);
    (void)(d == 0);
    (void)(p && q);
    (void)(!d);
    (void)(-uc);
    (void)(~us);
    (void)(+fl);
    (void)(i++);
    (void)(--n);
    (void)(p + 1);
    (void)(1 + p);
    (void)(p - q);
    (void)(str + i);
    (void)(i ? l : u);
    (void)(i ? p : 0);
    (void)(i ? d : fl);
    (void)(i = 2.5);
    (void)(d += i);
    (void)(i, d);
}
