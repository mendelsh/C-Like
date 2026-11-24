// gpu.run(..., k, ...) at tests/gpu_lists.c-l:34
#version 450
layout(local_size_x = 64) in;
struct s_0 {
    vec3 v_at;
    float v_power;
    int v_kind;
    bool v_on;
};
layout(std430, binding = 0) buffer B0 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
float f_shine(s_0 v_l, vec3 v_p) {
    vec3 v_d = (v_l.v_at - v_p);
    return (v_l.v_on ? ((v_l.v_power / ((1 + dot(v_d, v_d)))) + float(v_l.v_kind)) : 0);
}

void f_k(uint v_i) {
    float v_x = float(v_i);
    s_0 v_a = s_0(vec3(v_x, 0, 0), float(2), int(0), bool(false));
    s_0 v_b = s_0(vec3(0, v_x, 1), float(0), int(3), bool(true));
    s_0 v_c = s_0(vec3(0), float(v_x), int(0), bool(true));
    float v_w[5] = float[5](1, float(0), float(0), v_x, 7);
    int v_few[4] = int[4](9, int(0), int(0), int(0));
    vec3 v_here = vec3(1, 1, 1);
    (v_out[v_i] = (((((f_shine(v_a, v_here) + f_shine(v_b, v_here)) + f_shine(v_c, v_here)) + (v_w[3] * v_w[4])) + v_w[1]) + float(((v_few[0] + v_few[3])))));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_k(cl_i);
}
