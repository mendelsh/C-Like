// gpu.run(..., group_sum, ...) at tests/gpu_group_mem.c-l:52
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { float v_v[]; };
layout(std430, binding = 1) buffer B1 { float v_sums[]; };
shared float v_tile[64];
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void cl_wait_group() { groupMemoryBarrier(); barrier(); }
void f_group_sum(uint v_i, uint v_li) {
    (v_tile[v_li] = v_v[v_i]);
    cl_wait_group();
    for (uint v_half = (uint(v_tile.length()) / 2); (v_half > 0); (v_half /= 2)) {
        if ((v_li < v_half)) {
            (v_tile[v_li] += v_tile[(v_li + v_half)]);
        }
        cl_wait_group();
    }
    if ((v_li == 0)) {
        (v_sums[(v_i / uint(v_tile.length()))] = v_tile[0]);
    }
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    f_group_sum(cl_i, gl_LocalInvocationID.x);
}
// gpu.run(..., near_all, ...) at tests/gpu_group_mem.c-l:60
#version 450
layout(local_size_x = 128) in;
layout(std430, binding = 0) readonly buffer B0 { float v_x[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
shared float v_tile[128];
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void cl_wait_group() { groupMemoryBarrier(); barrier(); }
float cl_f_near_sum_b0_b2(uint v_i, uint v_li, uint cl_o_x, uint cl_n_x, uint cl_o_tile, uint cl_n_tile) {
    float v_s = 0;
    for (uint v_t = 0; (v_t < cl_n_x); (v_t += cl_n_tile)) {
        (v_tile[(cl_o_tile + uint(v_li))] = v_x[(cl_o_x + uint((v_t + v_li)))]);
        cl_wait_group();
        for (uint v_k = 0; (v_k < cl_n_tile); (v_k++)) {
            float v_d = (v_x[(cl_o_x + uint(v_i))] - v_tile[(cl_o_tile + uint(v_k))]);
            (v_s += (1 / ((1 + (v_d * v_d)))));
        }
        cl_wait_group();
    }
    return v_s;
}

void f_near_all(uint v_i, uint v_li) {
    (v_out[v_i] = cl_f_near_sum_b0_b2(v_i, v_li, 0u, uint(v_x.length()), 0u, uint(v_tile.length())));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    f_near_all(cl_i, gl_LocalInvocationID.x);
}
// gpu.run(..., group_sum, ...) at tests/gpu_group_mem.c-l:68
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { float v_v[]; };
layout(std430, binding = 1) buffer B1 { float v_sums[]; };
shared float v_tile[64];
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void cl_wait_group() { groupMemoryBarrier(); barrier(); }
void f_group_sum(uint v_i, uint v_li) {
    (v_tile[v_li] = v_v[v_i]);
    cl_wait_group();
    for (uint v_half = (uint(v_tile.length()) / 2); (v_half > 0); (v_half /= 2)) {
        if ((v_li < v_half)) {
            (v_tile[v_li] += v_tile[(v_li + v_half)]);
        }
        cl_wait_group();
    }
    if ((v_li == 0)) {
        (v_sums[(v_i / uint(v_tile.length()))] = v_tile[0]);
    }
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    f_group_sum(cl_i, gl_LocalInvocationID.x);
}
