// gpu.run(..., step, ...) at tests/gpu_structs.c-l:59
#version 450
layout(local_size_x = 64) in;
struct s_0 {
    float v_scale;
    bool v_flip;
    vec3 v_dir;
    uint v_skip;
};
struct s_1 {
    vec3 v_pos;
    float v_mass;
};
struct s_2 {
    s_0 v_opts;
    s_1 v_sun;
    mat3 v_turn;
    int v_steps;
};
layout(std430, binding = 0) readonly buffer B0 { float v_pos[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float cl_pv_w_0_0;
    layout(offset = 8) bool cl_pv_w_0_1;
    layout(offset = 16) vec3 cl_pv_w_0_2;
    layout(offset = 28) uint cl_pv_w_0_3;
    layout(offset = 32) vec3 cl_pv_w_1_0;
    layout(offset = 44) float cl_pv_w_1_1;
    layout(offset = 48) mat3 cl_pv_w_2;
    layout(offset = 96) int cl_pv_w_3;
} cl_p;
vec3 cl_get_v_pos(uint i) { return vec3(v_pos[3u * i], v_pos[3u * i + 1u], v_pos[3u * i + 2u]); }
vec3 cl_get_v_out(uint i) { return vec3(v_out[3u * i], v_out[3u * i + 1u], v_out[3u * i + 2u]); }
void cl_set_v_out(uint i, vec3 x) { v_out[3u * i] = x.x; v_out[3u * i + 1u] = x.y; v_out[3u * i + 2u] = x.z; }
s_1 f_pull(s_1 v_b, s_1 v_sun, float v_k) {
    vec3 v_d = (v_sun.v_pos - v_b.v_pos);
    s_1 v_r = s_1((v_b.v_pos + (v_d * ((v_k * v_sun.v_mass)))), float(v_b.v_mass));
    return v_r;
}

void f_step(uint v_i, s_2 v_w) {
    s_1 v_b = s_1(cl_get_v_pos(uint(v_i)), float(1));
    s_1 v_none = s_1(vec3(0), float(0));
    for (int v_s = 0; (v_s < v_w.v_steps); (v_s++)) {
        (v_b = f_pull(v_b, v_w.v_sun, 0.01f));
    }
    vec3 v_p = (v_w.v_turn * v_b.v_pos);
    if ((v_i == v_w.v_opts.v_skip)) {
        (v_p = vec3(0, 0, 0));
    }
    if (v_w.v_opts.v_flip) {
        (v_p = (-v_p));
    }
    cl_set_v_out(uint(v_i), (((v_p * v_w.v_opts.v_scale) + v_w.v_opts.v_dir) + (v_none.v_pos * v_none.v_mass)));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_step(cl_i, s_2(s_0(cl_p.cl_pv_w_0_0, cl_p.cl_pv_w_0_1, cl_p.cl_pv_w_0_2, cl_p.cl_pv_w_0_3), s_1(cl_p.cl_pv_w_1_0, cl_p.cl_pv_w_1_1), cl_p.cl_pv_w_2, cl_p.cl_pv_w_3));
}
