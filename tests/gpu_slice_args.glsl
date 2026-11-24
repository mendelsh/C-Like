// gpu.run(..., k, ...) at tests/gpu_slice_args.c-l:46
#version 450
layout(local_size_x = 64) in;
struct s_0 {
    float v_w[4];
};
layout(std430, binding = 0) readonly buffer B0 { float v_a[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
layout(std430, binding = 2) buffer B2 { float v_pts[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
vec3 cl_get_v_pts(uint i) { return vec3(v_pts[3u * i], v_pts[3u * i + 1u], v_pts[3u * i + 2u]); }
void cl_set_v_pts(uint i, vec3 x) { v_pts[3u * i] = x.x; v_pts[3u * i + 1u] = x.y; v_pts[3u * i + 2u] = x.z; }
void cl_f_fill_a5(inout float v_s[5], uint cl_o_s, uint cl_n_s, float v_v) {
    for (uint v_k = 0; (v_k < cl_n_s); (v_k++)) {
        (v_s[(cl_o_s + uint(v_k))] = (v_v + float(v_k)));
    }
}

void cl_f_fill_a4(inout float v_s[4], uint cl_o_s, uint cl_n_s, float v_v) {
    for (uint v_k = 0; (v_k < cl_n_s); (v_k++)) {
        (v_s[(cl_o_s + uint(v_k))] = (v_v + float(v_k)));
    }
}

float cl_f_sum_b0(uint cl_o_s, uint cl_n_s) {
    float v_t = 0;
    for (uint v_k = 0; (v_k < cl_n_s); (v_k++)) {
        (v_t += v_a[(cl_o_s + uint(v_k))]);
    }
    return v_t;
}

float cl_f_sum_a5(in float v_s[5], uint cl_o_s, uint cl_n_s) {
    float v_t = 0;
    for (uint v_k = 0; (v_k < cl_n_s); (v_k++)) {
        (v_t += v_s[(cl_o_s + uint(v_k))]);
    }
    return v_t;
}

float cl_f_sum_of_ends_b0(uint cl_o_s, uint cl_n_s) {
    return ((cl_n_s < 2) ? cl_f_sum_b0(cl_o_s, cl_n_s) : (cl_f_sum_b0((cl_o_s + uint(0)), (uint(1) - uint(0))) + cl_f_sum_b0((cl_o_s + uint((cl_n_s - 1))), (cl_n_s - uint((cl_n_s - 1))))));
}

float cl_f_sum_a4(in float v_s[4], uint cl_o_s, uint cl_n_s) {
    float v_t = 0;
    for (uint v_k = 0; (v_k < cl_n_s); (v_k++)) {
        (v_t += v_s[(cl_o_s + uint(v_k))]);
    }
    return v_t;
}

float cl_f_sum_of_ends_a5(in float v_s[5], uint cl_o_s, uint cl_n_s) {
    return ((cl_n_s < 2) ? cl_f_sum_a5(v_s, cl_o_s, cl_n_s) : (cl_f_sum_a5(v_s, (cl_o_s + uint(0)), (uint(1) - uint(0))) + cl_f_sum_a5(v_s, (cl_o_s + uint((cl_n_s - 1))), (cl_n_s - uint((cl_n_s - 1))))));
}

void cl_f_bump_b2(uint cl_o_s, uint cl_n_s) {
    for (uint v_k = 0; (v_k < cl_n_s); (v_k++)) {
        (v_pts[3u * (cl_o_s + uint(v_k)) + 1u] += 1);
    }
}

void f_k(uint v_i) {
    float v_mine[5] = float[5](1, 2, 3, float(0), float(0));
    cl_f_fill_a5(v_mine, (0u + uint(3)), (5u - uint(3)), float(v_i));
    s_0 v_box = s_0(float[4](1, 1, 1, 1));
    cl_f_fill_a4(v_box.v_w, 0u, 4u, 0.5f);
    uint v_lo = (v_i % 3);
    (v_out[v_i] = ((((cl_f_sum_b0((0u + uint(v_lo)), (uint((v_lo + 2)) - uint(v_lo))) + cl_f_sum_a5(v_mine, 0u, 5u)) + cl_f_sum_of_ends_b0((0u + uint(1)), (uint(v_a.length()) - uint(1)))) + cl_f_sum_a4(v_box.v_w, 0u, 4u)) + cl_f_sum_of_ends_a5(v_mine, (0u + uint(1)), (uint(4) - uint(1)))));
    if ((v_i == 0)) {
        cl_f_bump_b2((0u + uint(1)), (uint(3) - uint(1)));
    }
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_k(cl_i);
}
