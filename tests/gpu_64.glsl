// gpu.run(..., dbl, ...) at tests/gpu_64.c-l:38
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { double v_a[]; };
layout(std430, binding = 1) buffer B1 { double v_out[]; };
layout(std430, binding = 2) buffer B2 { double v_v[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 8) double v_k;
} cl_p;
dvec3 cl_get_v_v(uint i) { return dvec3(v_v[3u * i], v_v[3u * i + 1u], v_v[3u * i + 2u]); }
void cl_set_v_v(uint i, dvec3 x) { v_v[3u * i] = x.x; v_v[3u * i + 1u] = x.y; v_v[3u * i + 2u] = x.z; }
double f_third(double v_x) {
    return ((v_x / 3) + 0.1lf);
}

void f_dbl(uint v_i, double v_k) {
    double v_x = ((v_a[v_i] * 0.1lf) + v_k);
    double v_y = (sqrt(v_x) + f_third(v_x));
    (v_out[v_i] = (bool((v_i % 2)) ? v_y : max((v_y), (1e-300lf))));
    cl_set_v_v(uint(v_i), ((cl_get_v_v(uint(v_i)) * 0.5lf) + dvec3(0.1lf, 0.2lf, 0.3lf)));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_dbl(cl_i, cl_p.v_k);
}
// gpu.run(..., wide, ...) at tests/gpu_64.c-l:49
#version 450
#extension GL_ARB_gpu_shader_int64 : require
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { int64_t v_a[]; };
layout(std430, binding = 1) buffer B1 { uint64_t v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 8) int64_t v_big;
} cl_p;
void f_wide(uint64_t v_i, int64_t v_big) {
    int64_t v_x = int64_t((((uint64_t(v_a[uint(v_i)]) * 3000000000u) + uint64_t(v_big))));
    uint64_t v_u = (uint64_t(v_x) ^ 0xffffffff00000000ul);
    (v_out[uint(v_i)] = ((v_u / 7) + uint64_t(((v_i << 1)))));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_wide(cl_i, cl_p.v_big);
}
// gpu.sum(...) at tests/gpu_64.c-l:62
#version 450
layout(local_size_x = 128) in;
layout(std430, binding = 0) readonly buffer B0 { double v_in[]; };
layout(std430, binding = 1) buffer B1 { double v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint v_count;
    layout(offset = 8) uint v_stride;
} cl_p;
shared double cl_tile[128];
double cl_op(double x, double y) { return x + y; }
void main() {
    uint li = gl_LocalInvocationID.x, i = gl_GlobalInvocationID.x;
    bool has = i < cl_p.v_stride;
    double acc = v_in[has ? i : 0u];
    if (has) {
        for (uint j = i + cl_p.v_stride; j < cl_p.v_count; j += cl_p.v_stride) acc = cl_op(acc, v_in[j]);
    }
    cl_tile[li] = acc;
    uint first = gl_WorkGroupID.x * 128u;
    uint rem = cl_p.v_stride > first ? min(128u, cl_p.v_stride - first) : 0u;
    memoryBarrierShared();
    barrier();
    for (uint s = 64u; s > 0u; s >>= 1) {
        if (li < s && li + s < rem) cl_tile[li] = cl_op(cl_tile[li], cl_tile[li + s]);
        rem = min(rem, s);
        memoryBarrierShared();
        barrier();
    }
    if (li == 0u) v_out[gl_WorkGroupID.x] = cl_tile[0];
}
// gpu.max(...) at tests/gpu_64.c-l:62
#version 450
layout(local_size_x = 128) in;
layout(std430, binding = 0) readonly buffer B0 { double v_in[]; };
layout(std430, binding = 1) buffer B1 { double v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint v_count;
    layout(offset = 8) uint v_stride;
} cl_p;
shared double cl_tile[128];
double cl_op(double x, double y) { return x < y ? y : x; }
void main() {
    uint li = gl_LocalInvocationID.x, i = gl_GlobalInvocationID.x;
    bool has = i < cl_p.v_stride;
    double acc = v_in[has ? i : 0u];
    if (has) {
        for (uint j = i + cl_p.v_stride; j < cl_p.v_count; j += cl_p.v_stride) acc = cl_op(acc, v_in[j]);
    }
    cl_tile[li] = acc;
    uint first = gl_WorkGroupID.x * 128u;
    uint rem = cl_p.v_stride > first ? min(128u, cl_p.v_stride - first) : 0u;
    memoryBarrierShared();
    barrier();
    for (uint s = 64u; s > 0u; s >>= 1) {
        if (li < s && li + s < rem) cl_tile[li] = cl_op(cl_tile[li], cl_tile[li + s]);
        rem = min(rem, s);
        memoryBarrierShared();
        barrier();
    }
    if (li == 0u) v_out[gl_WorkGroupID.x] = cl_tile[0];
}
