// gpu.run(..., scale, ...) at tests/gpu_generic.c-l:30
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { float v_in[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_k;
} cl_p;
float cl_f_clamp_to_g_float(float v_x, float v_lo, float v_hi) {
    return ((v_x < v_lo) ? v_lo : ((v_x > v_hi) ? v_hi : v_x));
}

float cl_f_sum_of_g_float_b0(uint cl_o_s, uint cl_n_s) {
    float v_t = float(0);
    for (uint v_k = 0; (v_k < cl_n_s); (v_k++)) {
        (v_t += v_in[(cl_o_s + uint(v_k))]);
    }
    return v_t;
}

void cl_f_scale_g_float(uint v_i, float v_k) {
    (v_out[v_i] = (cl_f_clamp_to_g_float((v_in[v_i] * v_k), float(0), float(100)) + cl_f_sum_of_g_float_b0((0u + uint(0)), (uint(2) - uint(0)))));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    cl_f_scale_g_float(cl_i, cl_p.v_k);
}
// gpu.run(..., scale, ...) at tests/gpu_generic.c-l:31
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { int v_in[]; };
layout(std430, binding = 1) buffer B1 { int v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) int v_k;
} cl_p;
int cl_f_clamp_to_g_int(int v_x, int v_lo, int v_hi) {
    return ((v_x < v_lo) ? v_lo : ((v_x > v_hi) ? v_hi : v_x));
}

int cl_f_sum_of_g_int_b0(uint cl_o_s, uint cl_n_s) {
    int v_t = int(0);
    for (uint v_k = 0; (v_k < cl_n_s); (v_k++)) {
        (v_t += v_in[(cl_o_s + uint(v_k))]);
    }
    return v_t;
}

void cl_f_scale_g_int(uint v_i, int v_k) {
    (v_out[v_i] = (cl_f_clamp_to_g_int((v_in[v_i] * v_k), int(0), int(100)) + cl_f_sum_of_g_int_b0((0u + uint(0)), (uint(2) - uint(0)))));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    cl_f_scale_g_int(cl_i, cl_p.v_k);
}
// gpu.run(..., scale, ...) at tests/gpu_generic.c-l:32
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { double v_in[]; };
layout(std430, binding = 1) buffer B1 { double v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 8) double v_k;
} cl_p;
double cl_f_clamp_to_g_double(double v_x, double v_lo, double v_hi) {
    return ((v_x < v_lo) ? v_lo : ((v_x > v_hi) ? v_hi : v_x));
}

double cl_f_sum_of_g_double_b0(uint cl_o_s, uint cl_n_s) {
    double v_t = double(0);
    for (uint v_k = 0; (v_k < cl_n_s); (v_k++)) {
        (v_t += v_in[(cl_o_s + uint(v_k))]);
    }
    return v_t;
}

void cl_f_scale_g_double(uint v_i, double v_k) {
    (v_out[v_i] = (cl_f_clamp_to_g_double((v_in[v_i] * v_k), double(0), double(100)) + cl_f_sum_of_g_double_b0((0u + uint(0)), (uint(2) - uint(0)))));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    cl_f_scale_g_double(cl_i, cl_p.v_k);
}
// gpu.run(..., mix2, ...) at tests/gpu_generic.c-l:34
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { int v_a[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
float cl_f_clamp_to_g_float(float v_x, float v_lo, float v_hi) {
    return ((v_x < v_lo) ? v_lo : ((v_x > v_hi) ? v_hi : v_x));
}

void cl_f_mix2_g_int_float(uint v_i) {
    (v_out[v_i] = ((float(v_a[v_i]) / float(2)) + cl_f_clamp_to_g_float(float(v_i), float(1), float(3))));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    cl_f_mix2_g_int_float(cl_i);
}
