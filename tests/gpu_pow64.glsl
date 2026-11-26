// gpu.run(..., dp, ...) at tests/gpu_pow64.c-l:31
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { double v_x[]; };
layout(std430, binding = 1) readonly buffer B1 { double v_y[]; };
layout(std430, binding = 2) buffer B2 { double v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
double cl_powdi(double x, int n) {
    uint m = uint(n < 0 ? -n : n);
    double r = 1.0lf;
    while (m != 0u) {
        if ((m & 1u) != 0u) r *= x;
        x *= x;
        m >>= 1;
    }
    return n < 0 ? 1.0lf / r : r;
}
double cl_log2d(double x) {
    int e;
    double m = frexp(x, e);
    if (m < 0.70710678118654752lf) {
        m *= 2.0lf;
        e -= 1;
    }
    double s = (m - 1.0lf) / (m + 1.0lf), s2 = s * s, sum = 0.0lf;
    for (int k = 12; k >= 0; k--) sum = sum * s2 + 1.0lf / double(2 * k + 1);
    return double(e) + 2.0lf * s * sum * 1.4426950408889634074lf;
}
double cl_exp2d(double t) {
    if (t > 1100.0lf) t = 1100.0lf;
    if (t < -1100.0lf) t = -1100.0lf;
    double n = floor(t + 0.5lf);
    double z = (t - n) * 0.69314718055994530942lf, r = 1.0lf;
    for (int k = 16; k >= 1; k--) r = 1.0lf + r * z / double(k);
    return ldexp(r, int(n));
}
double cl_powd(double x, double y) {
    double inf = packDouble2x32(uvec2(0u, 0x7ff00000u));
    if (y == 0.0lf || x == 1.0lf) return 1.0lf;
    if (isnan(x) || isnan(y)) return x + y;
    bool whole = !isinf(y) && y == trunc(y);
    if (whole && abs(y) <= 64.0lf) return cl_powdi(x, int(y));
    bool odd = whole && abs(y) < 9007199254740992.0lf && mod(abs(y), 2.0lf) == 1.0lf;
    double ax = abs(x), r;
    if (isinf(y)) {
        if (ax == 1.0lf) return 1.0lf;
        return (ax > 1.0lf) == (y > 0.0lf) ? inf : 0.0lf;
    }
    if (x < 0.0lf && !whole) return packDouble2x32(uvec2(0u, 0x7ff80000u));
    if (ax == 0.0lf) r = y < 0.0lf ? inf : 0.0lf;
    else if (isinf(ax)) r = y < 0.0lf ? 0.0lf : inf;
    else if (y == 0.5lf) r = sqrt(ax);
    else r = cl_exp2d(y * cl_log2d(ax));
    return odd && (x < 0.0lf || (x == 0.0lf && unpackDouble2x32(x).y != 0u)) ? -r : r;
}
void f_dp(uint v_i) {
    (v_out[v_i] = cl_powd(double(v_x[v_i]), double(v_y[v_i])));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_dp(cl_i);
}
// gpu.run(..., ip, ...) at tests/gpu_pow64.c-l:46
#version 450
#extension GL_ARB_gpu_shader_int64 : require
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { int64_t v_a[]; };
layout(std430, binding = 1) buffer B1 { uint64_t v_u[]; };
layout(std430, binding = 2) buffer B2 { int64_t v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
uint64_t cl_upow64(uint64_t a, uint64_t n) {
    uint64_t r = 1ul;
    while (n != 0ul) {
        if ((n & 1ul) != 0ul) r *= a;
        a *= a;
        n >>= 1;
    }
    return r;
}
uint64_t cl_upow64_i(uint64_t a, int64_t n) {
    if (n < 0l) return a == 1ul ? 1ul : 0ul;
    return cl_upow64(a, uint64_t(n));
}
int64_t cl_ipow64(int64_t a, int64_t n) {
    if (n < 0l) return a == 1l ? 1l : a == -1l ? ((n & 1l) != 0l ? -1l : 1l) : 0l;
    return int64_t(cl_upow64(uint64_t(a), uint64_t(n)));
}
uint64_t cl_rotl64(uint64_t x, uint n) { return (x << (n & 63u)) | (x >> ((0u - n) & 63u)); }
uint64_t cl_rotr64(uint64_t x, uint n) { return (x >> (n & 63u)) | (x << ((0u - n) & 63u)); }
void f_ip(uint v_i) {
    int64_t v_e = (int64_t(((v_i % 5))) + 30);
    (v_out[v_i] = (cl_ipow64(int64_t(v_a[v_i]), int64_t(v_e)) + (cl_ipow64(int64_t(v_a[v_i]), int64_t((-1))))));
    (v_u[v_i] = ((cl_rotl64(uint64_t(v_u[v_i]), uint((int(v_i) * 7)))) ^ (((cl_rotr64(uint64_t(uint64_t(v_a[v_i])), uint(61))) + (cl_upow64(uint64_t(uint64_t(v_i)), uint64_t(3u)))))));
    int v_small = (int(v_i) - 2);
    (v_out[v_i] += int64_t((int(cl_ipow64(int64_t(v_small), int64_t(int64_t(3)))))));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_ip(cl_i);
}
