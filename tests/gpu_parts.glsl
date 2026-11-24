// gpu.run(..., parts, ...) at tests/gpu_parts.c-l:40
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) buffer B0 { float v_v[]; };
layout(std430, binding = 1) buffer B1 { float v_m[]; };
layout(std430, binding = 2) buffer B2 { uint v_on[]; };
layout(std430, binding = 3) buffer B3 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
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
void cl_set_v_v_zx(uint b, vec2 x) { v_v[b + 2u] = x.x; v_v[b + 0u] = x.y; }
void cl_set_v_m_yz(uint b, vec2 x) { v_m[b + 1u] = x.x; v_m[b + 2u] = x.y; }
void cl_setcol_v_m(uint i, uint c, vec3 x) { uint b = 9u * i + 3u * c; v_m[b] = x.x; v_m[b + 1u] = x.y; v_m[b + 2u] = x.z; }
vec3 cl_get_v_v(uint i) { return vec3(v_v[3u * i], v_v[3u * i + 1u], v_v[3u * i + 2u]); }
void cl_set_v_v(uint i, vec3 x) { v_v[3u * i] = x.x; v_v[3u * i + 1u] = x.y; v_v[3u * i + 2u] = x.z; }
mat3 cl_get_v_m(uint i) { return mat3(v_m[9u * i], v_m[9u * i + 1u], v_m[9u * i + 2u], v_m[9u * i + 3u], v_m[9u * i + 4u], v_m[9u * i + 5u], v_m[9u * i + 6u], v_m[9u * i + 7u], v_m[9u * i + 8u]); }
void cl_set_v_m(uint i, mat3 x) { v_m[9u * i] = x[0].x; v_m[9u * i + 1u] = x[0].y; v_m[9u * i + 2u] = x[0].z; v_m[9u * i + 3u] = x[1].x; v_m[9u * i + 4u] = x[1].y; v_m[9u * i + 5u] = x[1].z; v_m[9u * i + 6u] = x[2].x; v_m[9u * i + 7u] = x[2].y; v_m[9u * i + 8u] = x[2].z; }
bool cl_get_v_on(uint i) { return v_on[i] != 0u; }
void cl_set_v_on(uint i, bool x) { v_on[i] = x ? 1u : 0u; }
void f_parts(uint v_i) {
    int v_c = int(((v_i % 3)));
    (v_v[3u * uint(v_i) + 1u] = float(v_i));
    (v_v[3u * uint(v_i) + uint(2)] += 1.5f);
    (v_v[3u * uint(v_i) + 0u] = cl_powf(float(cl_get_v_v(uint(v_i)).x), float(2)));
    (v_v[3u * uint(v_i) + 2u]++);
    cl_set_v_v_zx(3u * uint(v_i), cl_get_v_v(uint(v_i)).zx + (vec2(0.25f, 0.5f)));
    cl_set_v_m_yz(9u * uint(v_i) + 3u * uint(2), vec2(7, 8));
    cl_setcol_v_m(uint(v_i), uint(1), vec3(1, 2, 3));
    cl_setcol_v_m(uint(v_i), uint(2), cl_get_v_m(uint(v_i))[2] + (cl_get_v_v(uint(v_i))));
    (v_m[9u * uint(v_i) + 3u * uint(0) + 1u] = (-1));
    (v_m[9u * uint(v_i) + 3u * uint(uint(v_c)) + uint(2)] *= 3);
    (--v_m[9u * uint(v_i) + 3u * uint(2) + 0u]);
    cl_set_v_on(uint(v_i), bool(int(cl_get_v_on(uint(v_i))) ^ int(((v_i % 2) == 0))));
    mat3 v_a = cl_get_v_m(uint(v_i));
    (v_a[0].z = 9);
    (v_out[v_i] = ((v_a[0].z + cl_get_v_m(uint(v_i))[2][1]) + cl_get_v_v(uint(v_i))[0]));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_parts(cl_i);
}
