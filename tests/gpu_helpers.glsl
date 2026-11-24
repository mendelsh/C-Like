// gpu.run(..., k, ...) at tests/gpu_helpers.c-l:45
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { float v_a[]; };
layout(std430, binding = 1) readonly buffer B1 { float v_b[]; };
layout(std430, binding = 2) buffer B2 { float v_out[]; };
layout(std430, binding = 3) buffer B3 { float v_out2[]; };
layout(std430, binding = 4) buffer B4 { float v_p[]; };
layout(std430, binding = 5) readonly buffer B5 { float v_v[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
vec3 cl_get_v_p(uint i) { return vec3(v_p[3u * i], v_p[3u * i + 1u], v_p[3u * i + 2u]); }
void cl_set_v_p(uint i, vec3 x) { v_p[3u * i] = x.x; v_p[3u * i + 1u] = x.y; v_p[3u * i + 2u] = x.z; }
vec3 cl_get_v_v(uint i) { return vec3(v_v[3u * i], v_v[3u * i + 1u], v_v[3u * i + 2u]); }
void cl_f_put_b2(uint cl_o_out, uint cl_n_out, uint v_i, float v_v) {
    (v_out[(cl_o_out + uint(v_i))] = v_v);
}

float cl_f_at_b0(uint cl_o_s, uint cl_n_s, int v_i) {
    if ((v_i < 0)) {
        (v_i = 0);
    }
    if ((v_i >= int(cl_n_s))) {
        (v_i = (int(cl_n_s) - 1));
    }
    return v_a[(cl_o_s + uint(uint(v_i)))];
}

float cl_f_smooth_b0(uint cl_o_s, uint cl_n_s, uint v_i) {
    return ((((cl_f_at_b0(cl_o_s, cl_n_s, (int(v_i) - 1)) + cl_f_at_b0(cl_o_s, cl_n_s, int(v_i))) + cl_f_at_b0(cl_o_s, cl_n_s, (int(v_i) + 1)))) / 3);
}

float cl_f_at_b1(uint cl_o_s, uint cl_n_s, int v_i) {
    if ((v_i < 0)) {
        (v_i = 0);
    }
    if ((v_i >= int(cl_n_s))) {
        (v_i = (int(cl_n_s) - 1));
    }
    return v_b[(cl_o_s + uint(uint(v_i)))];
}

float cl_f_smooth_b1(uint cl_o_s, uint cl_n_s, uint v_i) {
    return ((((cl_f_at_b1(cl_o_s, cl_n_s, (int(v_i) - 1)) + cl_f_at_b1(cl_o_s, cl_n_s, int(v_i))) + cl_f_at_b1(cl_o_s, cl_n_s, (int(v_i) + 1)))) / 3);
}

void cl_f_put_b3(uint cl_o_out, uint cl_n_out, uint v_i, float v_v) {
    (v_out2[(cl_o_out + uint(v_i))] = v_v);
}

void cl_f_push_b4_b5(uint cl_o_p, uint cl_n_p, uint cl_o_v, uint cl_n_v, uint v_i) {
    cl_set_v_p((cl_o_p + uint(v_i)), cl_get_v_p((cl_o_p + uint(v_i))) + (cl_get_v_v((cl_o_v + uint(v_i)))));
}

void f_k(uint v_i) {
    cl_f_put_b2(0u, uint(v_out.length()), v_i, (cl_f_smooth_b0(0u, uint(v_a.length()), v_i) + cl_f_smooth_b1(0u, uint(v_b.length()), v_i)));
    cl_f_put_b3(0u, uint(v_out2.length()), v_i, (cl_f_at_b0(0u, uint(v_a.length()), (int(v_i) + 2)) - cl_f_at_b1(0u, uint(v_b.length()), (-1))));
    if ((v_i < uint(v_p.length() / 3))) {
        cl_f_push_b4_b5(0u, uint(v_p.length() / 3), 0u, uint(v_v.length() / 3), v_i);
    }
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_k(cl_i);
}
