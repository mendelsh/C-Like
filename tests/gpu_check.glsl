// gpu.run(..., add_ab, ...) at tests/gpu_check.c-l:32
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { float v_a[]; };
layout(std430, binding = 1) readonly buffer B1 { float v_b[]; };
layout(std430, binding = 2) buffer B2 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_k;
} cl_p;
const float c_SCALE = 2.0f;
float f_twice(float v_x) {
    return (v_x * c_SCALE);
}

void f_add_ab(uint v_i, float v_k) {
    float v_s = (v_a[v_i] + v_b[v_i]);
    (v_out[v_i] = (f_twice(sqrt(v_s)) * v_k));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_add_ab(cl_i, cl_p.v_k);
}
// gpu.run(..., move, ...) at tests/gpu_check.c-l:44
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) buffer B0 { float v_pos[]; };
layout(std430, binding = 1) readonly buffer B1 { float v_vel[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_dt;
} cl_p;
vec3 cl_get_v_pos(uint i) { return vec3(v_pos[3u * i], v_pos[3u * i + 1u], v_pos[3u * i + 2u]); }
void cl_set_v_pos(uint i, vec3 x) { v_pos[3u * i] = x.x; v_pos[3u * i + 1u] = x.y; v_pos[3u * i + 2u] = x.z; }
vec3 cl_get_v_vel(uint i) { return vec3(v_vel[3u * i], v_vel[3u * i + 1u], v_vel[3u * i + 2u]); }
void f_move(float v_dt, uint v_i) {
    cl_set_v_pos(uint(v_i), (cl_get_v_pos(uint(v_i)) + (cl_get_v_vel(uint(v_i)) * v_dt)));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_move(cl_p.v_dt, cl_i);
}
