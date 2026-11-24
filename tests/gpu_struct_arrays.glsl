// gpu.run(..., apply, ...) at tests/gpu_struct_arrays.c-l:34
#version 450
layout(local_size_x = 64) in;
struct s_0 {
    float v_w;
    int v_at;
};
struct s_1 {
    float v_w[3];
    vec3 v_dirs[2];
    s_0 v_taps[2];
    int v_grid[2][2];
    bool v_on;
};
layout(std430, binding = 0) readonly buffer B0 { float v_in[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float cl_pv_f_0_0;
    layout(offset = 8) float cl_pv_f_0_1;
    layout(offset = 12) float cl_pv_f_0_2;
    layout(offset = 16) vec3 cl_pv_f_1_0;
    layout(offset = 32) vec3 cl_pv_f_1_1;
    layout(offset = 44) float cl_pv_f_2_0_0;
    layout(offset = 48) int cl_pv_f_2_0_1;
    layout(offset = 52) float cl_pv_f_2_1_0;
    layout(offset = 56) int cl_pv_f_2_1_1;
    layout(offset = 60) int cl_pv_f_3_0_0;
    layout(offset = 64) int cl_pv_f_3_0_1;
    layout(offset = 68) int cl_pv_f_3_1_0;
    layout(offset = 72) int cl_pv_f_3_1_1;
    layout(offset = 76) bool cl_pv_f_4;
} cl_p;
void f_apply(uint v_i, s_1 v_f) {
    float v_s = 0;
    for (int v_k = 0; (v_k < 3); (v_k++)) {
        (v_s += (v_f.v_w[v_k] * v_in[(((v_i + uint(v_k))) % uint(v_in.length()))]));
    }
    for (int v_k = 0; (v_k < 2); (v_k++)) {
        (v_s += (v_f.v_taps[v_k].v_w * v_in[(((uint(v_f.v_taps[v_k].v_at) + v_i)) % uint(v_in.length()))]));
    }
    (v_s += ((dot(v_f.v_dirs[0], v_f.v_dirs[1])) + float(((v_f.v_grid[1][0] - v_f.v_grid[0][1])))));
    (v_out[v_i] = (v_f.v_on ? v_s : (-v_s)));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_apply(cl_i, s_1(float[3](cl_p.cl_pv_f_0_0, cl_p.cl_pv_f_0_1, cl_p.cl_pv_f_0_2), vec3[2](cl_p.cl_pv_f_1_0, cl_p.cl_pv_f_1_1), s_0[2](s_0(cl_p.cl_pv_f_2_0_0, cl_p.cl_pv_f_2_0_1), s_0(cl_p.cl_pv_f_2_1_0, cl_p.cl_pv_f_2_1_1)), int[2][2](int[2](cl_p.cl_pv_f_3_0_0, cl_p.cl_pv_f_3_0_1), int[2](cl_p.cl_pv_f_3_1_0, cl_p.cl_pv_f_3_1_1)), cl_p.cl_pv_f_4));
}
