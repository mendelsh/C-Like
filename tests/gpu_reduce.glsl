// gpu.sum(...) at tests/gpu_reduce.c-l:63
#version 450
layout(local_size_x = 128) in;
layout(std430, binding = 0) readonly buffer B0 { int v_in[]; };
layout(std430, binding = 1) buffer B1 { int v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint v_count;
    layout(offset = 8) uint v_stride;
} cl_p;
shared int cl_tile[128];
int cl_op(int x, int y) { return x + y; }
void main() {
    uint li = gl_LocalInvocationID.x, i = gl_GlobalInvocationID.x;
    bool has = i < cl_p.v_stride;
    int acc = v_in[has ? i : 0u];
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
// gpu.min(...) at tests/gpu_reduce.c-l:63
#version 450
layout(local_size_x = 128) in;
layout(std430, binding = 0) readonly buffer B0 { int v_in[]; };
layout(std430, binding = 1) buffer B1 { int v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint v_count;
    layout(offset = 8) uint v_stride;
} cl_p;
shared int cl_tile[128];
int cl_op(int x, int y) { return y < x ? y : x; }
void main() {
    uint li = gl_LocalInvocationID.x, i = gl_GlobalInvocationID.x;
    bool has = i < cl_p.v_stride;
    int acc = v_in[has ? i : 0u];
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
// gpu.max(...) at tests/gpu_reduce.c-l:63
#version 450
layout(local_size_x = 128) in;
layout(std430, binding = 0) readonly buffer B0 { int v_in[]; };
layout(std430, binding = 1) buffer B1 { int v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint v_count;
    layout(offset = 8) uint v_stride;
} cl_p;
shared int cl_tile[128];
int cl_op(int x, int y) { return x < y ? y : x; }
void main() {
    uint li = gl_LocalInvocationID.x, i = gl_GlobalInvocationID.x;
    bool has = i < cl_p.v_stride;
    int acc = v_in[has ? i : 0u];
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
// gpu.reduce(...) at tests/gpu_reduce.c-l:64
#version 450
layout(local_size_x = 128) in;
layout(std430, binding = 0) readonly buffer B0 { int v_in[]; };
layout(std430, binding = 1) buffer B1 { int v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint v_count;
    layout(offset = 8) uint v_stride;
} cl_p;
int f_bigger_abs(int v_x, int v_y) {
    int v_ax = ((v_x < 0) ? (-v_x) : v_x);
    int v_ay = ((v_y < 0) ? (-v_y) : v_y);
    return (((v_ax > v_ay) || (((v_ax == v_ay) && (v_x > v_y)))) ? v_x : v_y);
}

shared int cl_tile[128];
int cl_op(int x, int y) { return f_bigger_abs(x, y); }
void main() {
    uint li = gl_LocalInvocationID.x, i = gl_GlobalInvocationID.x;
    bool has = i < cl_p.v_stride;
    int acc = v_in[has ? i : 0u];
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
// gpu.sum(...) at tests/gpu_reduce.c-l:64
#version 450
layout(local_size_x = 128) in;
layout(std430, binding = 0) readonly buffer B0 { float v_in[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint v_count;
    layout(offset = 8) uint v_stride;
} cl_p;
shared float cl_tile[128];
float cl_op(float x, float y) { return x + y; }
void main() {
    uint li = gl_LocalInvocationID.x, i = gl_GlobalInvocationID.x;
    bool has = i < cl_p.v_stride;
    float acc = v_in[has ? i : 0u];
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
// gpu.reduce(...) at tests/gpu_reduce.c-l:65
#version 450
layout(local_size_x = 128) in;
layout(std430, binding = 0) readonly buffer B0 { float v_in[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint v_count;
    layout(offset = 8) uint v_stride;
} cl_p;
float cl_f_add_g_float(float v_x, float v_y) {
    return (v_x + v_y);
}

shared float cl_tile[128];
float cl_op(float x, float y) { return cl_f_add_g_float(x, y); }
void main() {
    uint li = gl_LocalInvocationID.x, i = gl_GlobalInvocationID.x;
    bool has = i < cl_p.v_stride;
    float acc = v_in[has ? i : 0u];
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
// gpu.reduce(...) at tests/gpu_reduce.c-l:84
#version 450
layout(local_size_x = 128) in;
layout(std430, binding = 0) readonly buffer B0 { uint v_in[]; };
layout(std430, binding = 1) buffer B1 { uint v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint v_count;
    layout(offset = 8) uint v_stride;
} cl_p;
uint f_or_bits(uint v_x, uint v_y) {
    return (v_x | v_y);
}

shared uint cl_tile[128];
uint cl_op(uint x, uint y) { return f_or_bits(x, y); }
void main() {
    uint li = gl_LocalInvocationID.x, i = gl_GlobalInvocationID.x;
    bool has = i < cl_p.v_stride;
    uint acc = v_in[has ? i : 0u];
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
// gpu.sum(...) at tests/gpu_reduce.c-l:95
#version 450
#extension GL_ARB_gpu_shader_int64 : require
layout(local_size_x = 128) in;
layout(std430, binding = 0) readonly buffer B0 { int64_t v_in[]; };
layout(std430, binding = 1) buffer B1 { int64_t v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint v_count;
    layout(offset = 8) uint v_stride;
} cl_p;
shared int64_t cl_tile[128];
int64_t cl_op(int64_t x, int64_t y) { return x + y; }
void main() {
    uint li = gl_LocalInvocationID.x, i = gl_GlobalInvocationID.x;
    bool has = i < cl_p.v_stride;
    int64_t acc = v_in[has ? i : 0u];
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
// gpu.sum(...) at tests/gpu_reduce.c-l:106
#version 450
layout(local_size_x = 128) in;
layout(std430, binding = 0) readonly buffer B0 { vec2 v_in[]; };
layout(std430, binding = 1) buffer B1 { vec2 v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint v_count;
    layout(offset = 8) uint v_stride;
} cl_p;
shared vec2 cl_tile[128];
vec2 cl_op(vec2 x, vec2 y) { return x + y; }
void main() {
    uint li = gl_LocalInvocationID.x, i = gl_GlobalInvocationID.x;
    bool has = i < cl_p.v_stride;
    vec2 acc = v_in[has ? i : 0u];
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
// gpu.reduce(...) at tests/gpu_reduce.c-l:106
#version 450
layout(local_size_x = 128) in;
layout(std430, binding = 0) readonly buffer B0 { vec2 v_in[]; };
layout(std430, binding = 1) buffer B1 { vec2 v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint v_count;
    layout(offset = 8) uint v_stride;
} cl_p;
vec2 f_vmax(vec2 v_a, vec2 v_b) {
    return vec2(((v_a.x > v_b.x) ? v_a.x : v_b.x), ((v_a.y > v_b.y) ? v_a.y : v_b.y));
}

shared vec2 cl_tile[128];
vec2 cl_op(vec2 x, vec2 y) { return f_vmax(x, y); }
void main() {
    uint li = gl_LocalInvocationID.x, i = gl_GlobalInvocationID.x;
    bool has = i < cl_p.v_stride;
    vec2 acc = v_in[has ? i : 0u];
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
// gpu.sum(...) at tests/gpu_reduce.c-l:114
#version 450
layout(local_size_x = 128) in;
layout(std430, binding = 0) readonly buffer B0 { int v_in[]; };
layout(std430, binding = 1) buffer B1 { int v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint v_count;
    layout(offset = 8) uint v_stride;
} cl_p;
shared int cl_tile[128];
int cl_op(int x, int y) { return x + y; }
void main() {
    uint li = gl_LocalInvocationID.x, i = gl_GlobalInvocationID.x;
    bool has = i < cl_p.v_stride;
    int acc = v_in[has ? i : 0u];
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
// gpu.min(...) at tests/gpu_reduce.c-l:115
#version 450
layout(local_size_x = 128) in;
layout(std430, binding = 0) readonly buffer B0 { int v_in[]; };
layout(std430, binding = 1) buffer B1 { int v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint v_count;
    layout(offset = 8) uint v_stride;
} cl_p;
shared int cl_tile[128];
int cl_op(int x, int y) { return y < x ? y : x; }
void main() {
    uint li = gl_LocalInvocationID.x, i = gl_GlobalInvocationID.x;
    bool has = i < cl_p.v_stride;
    int acc = v_in[has ? i : 0u];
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
// gpu.max(...) at tests/gpu_reduce.c-l:122
#version 450
layout(local_size_x = 128) in;
layout(std430, binding = 0) readonly buffer B0 { int v_in[]; };
layout(std430, binding = 1) buffer B1 { int v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint v_count;
    layout(offset = 8) uint v_stride;
} cl_p;
shared int cl_tile[128];
int cl_op(int x, int y) { return x < y ? y : x; }
void main() {
    uint li = gl_LocalInvocationID.x, i = gl_GlobalInvocationID.x;
    bool has = i < cl_p.v_stride;
    int acc = v_in[has ? i : 0u];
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
