// gpu.run(..., ipow, ...) at tests/gpu_ops.c-l:71
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { int v_a[]; };
layout(std430, binding = 1) buffer B1 { int v_out[]; };
layout(std430, binding = 2) buffer B2 { uint v_uout[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
uint cl_upow(uint a, uint n) {
    uint r = 1u;
    while (n != 0u) {
        if ((n & 1u) != 0u) r *= a;
        a *= a;
        n >>= 1;
    }
    return r;
}
uint cl_upow_i(uint a, int n) {
    if (n < 0) return a == 1u ? 1u : 0u;
    return cl_upow(a, uint(n));
}
int cl_ipow(int a, int n) {
    if (n < 0) return a == 1 ? 1 : a == -1 ? ((n & 1) != 0 ? -1 : 1) : 0;
    return int(cl_upow(uint(a), uint(n)));
}
void f_ipow(int v_i) {
    int v_e = ((v_i % 7) - 2);
    (v_out[v_i] = cl_ipow(int(v_a[v_i]), int(v_e)));
    uint v_u = (uint(v_a[v_i]) + 3u);
    (v_uout[v_i] = (cl_upow(uint(v_u), uint(uint(((v_i % 5))))) + (cl_upow_i(uint(v_u), int(9)))));
    int v_w = v_a[v_i];
    (v_w = cl_ipow(int(v_w), int(2)));
    (v_out[v_i] += v_w);
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_ipow(int(cl_i));
}
// gpu.run(..., fpow, ...) at tests/gpu_ops.c-l:78
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { float v_x[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_half;
} cl_p;
float cl_powfi(float x, int n) {
    uint m = uint(n < 0 ? -n : n);
    float r = 1.0;
    while (m != 0u) {
        if ((m & 1u) != 0u) r *= x;
        x *= x;
        m >>= 1;
    }
    return n < 0 ? 1.0 / r : r;
}
float cl_powf(float x, float y) {
    float inf = uintBitsToFloat(0x7f800000u);
    if (y == 0.0 || x == 1.0) return 1.0;
    if (isnan(x) || isnan(y)) return x + y;
    bool whole = !isinf(y) && y == trunc(y);
    if (whole && abs(y) <= 64.0) return cl_powfi(x, int(y));
    bool odd = whole && abs(y) < 16777216.0 && (int(abs(y)) & 1) != 0;
    float ax = abs(x), r;
    if (isinf(y)) {
        if (ax == 1.0) return 1.0;
        return (ax > 1.0) == (y > 0.0) ? inf : 0.0;
    }
    if (x < 0.0 && !whole) return uintBitsToFloat(0x7fc00000u);
    if (ax == 0.0) r = y < 0.0 ? inf : 0.0;
    else if (isinf(ax)) r = y < 0.0 ? 0.0 : inf;
    else if (y == 0.5) r = sqrt(ax);
    else r = exp2(y * log2(ax));
    return odd && (x < 0.0 || (x == 0.0 && floatBitsToUint(x) != 0u)) ? -r : r;
}
void f_fpow(uint v_i, float v_half) {
    float v_v = v_x[v_i];
    (v_out[(4 * v_i)] = cl_powf(float(v_v), float(3)));
    (v_out[((4 * v_i) + 1)] = cl_powf(float(v_v), float((-2))));
    (v_out[((4 * v_i) + 2)] = cl_powf(float((((v_v < 0) ? (-v_v) : v_v))), float(v_half)));
    (v_out[((4 * v_i) + 3)] = cl_powf(float((((v_v < 0) ? (-v_v) : v_v))), float(1.7f)));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_fpow(cl_i, cl_p.v_half);
}
// gpu.run(..., rot, ...) at tests/gpu_ops.c-l:89
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { uint v_a[]; };
layout(std430, binding = 1) buffer B1 { uint v_out[]; };
layout(std430, binding = 2) buffer B2 { int v_sout[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
uint cl_rotl(uint x, uint n) { return (x << (n & 31u)) | (x >> ((0u - n) & 31u)); }
uint cl_rotr(uint x, uint n) { return (x >> (n & 31u)) | (x << ((0u - n) & 31u)); }
void f_rot(uint v_i) {
    (v_out[v_i] = ((cl_rotl(uint(v_a[v_i]), uint(v_i))) ^ (cl_rotr(uint(v_a[v_i]), uint(((v_i + 32)))))));
    int v_s = int(v_a[v_i]);
    (v_s = int(cl_rotl(uint(v_s), uint(5))));
    (v_sout[v_i] = int(cl_rotr(uint(v_s), uint(1))));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_rot(cl_i);
}
// gpu.run(..., defers, ...) at tests/gpu_ops.c-l:96
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) buffer B0 { int v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
int f_clamp_add(int v_x, int v_y) {
    int v_r = v_x;
    (v_r += v_y);
    {
        int cl_r = v_r;
        (v_r = ((v_r > 100) ? 100 : v_r));
        return cl_r;
    }
    (v_r = ((v_r > 100) ? 100 : v_r));
}

void f_defers(int v_i) {
    int v_n = 0;
    {
        (v_n += 1);
        (v_n += 1000);
    }
    for (int v_k = 0; (v_k < 10); (v_k++)) {
        if ((v_k == (v_i % 4))) {
            {
                (v_n += 10);
                continue;
            }
        }
        if ((v_k == 6)) {
            {
                (v_n += 10);
                break;
            }
        }
        (v_n += 1);
        (v_n += 10);
    }
    switch ((v_i % 3)) {
    case 0:
        {
            (v_n += 3);
            {
                (v_n *= 2);
                break;
            }
            (v_n *= 2);
        }
    default:
        (v_n += 7);
        break;
    }
    (v_out[v_i] = (f_clamp_add(v_n, v_i) + v_n));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_defers(int(cl_i));
}
