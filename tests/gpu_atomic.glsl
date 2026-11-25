// gpu.run(..., histogram, ...) at tests/gpu_atomic.c-l:45
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { uint v_v[]; };
layout(std430, binding = 1) buffer B1 { int v_counts[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_histogram(uint v_i) {
    atomicAdd(v_counts[(v_v[v_i] % 16)], int((1)));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_histogram(cl_i);
}
// gpu.run(..., gather, ...) at tests/gpu_atomic.c-l:53
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { uint v_v[]; };
layout(std430, binding = 1) buffer B1 { uint v_n[]; };
layout(std430, binding = 2) buffer B2 { uint v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_gather(uint v_i) {
    if (((v_v[v_i] % 2) == 1)) {
        uint v_at = atomicAdd(v_n[0], uint((1u)));
        (v_out[v_at] = v_v[v_i]);
    }
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_gather(cl_i);
}
// gpu.run(..., extremes, ...) at tests/gpu_atomic.c-l:65
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { uint v_v[]; };
layout(std430, binding = 1) buffer B1 { uint v_big[]; };
layout(std430, binding = 2) buffer B2 { int v_small[]; };
layout(std430, binding = 3) buffer B3 { int v_owner[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_extremes(uint v_i) {
    atomicMax(v_big[0], uint((v_v[v_i])));
    atomicMin(v_small[0], int(((int(((v_v[v_i] % 1000))) - 500))));
    atomicCompSwap(v_owner[(v_v[v_i] % 4)], int(((-1))), int((int(v_i))));
    atomicAdd(v_small[1], int(0 - (2)));
    atomicOr(v_big[1], uint(((1u << ((v_v[v_i] % 32))))));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_extremes(cl_i);
}
