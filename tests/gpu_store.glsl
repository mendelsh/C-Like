// gpu.run(..., step, ...) at tests/gpu_store.c-l:38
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
void f_step(uint v_i, float v_dt) {
    cl_set_v_pos(uint(v_i), cl_get_v_pos(uint(v_i)) + ((cl_get_v_vel(uint(v_i)) * v_dt)));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_step(cl_i, cl_p.v_dt);
}
// gpu.run(..., step, ...) at tests/gpu_store.c-l:48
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
void f_step(uint v_i, float v_dt) {
    cl_set_v_pos(uint(v_i), cl_get_v_pos(uint(v_i)) + ((cl_get_v_vel(uint(v_i)) * v_dt)));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_step(cl_i, cl_p.v_dt);
}
// b.add(..., flip, ...) at tests/gpu_store.c-l:58
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) buffer B0 { uint v_on[]; };
layout(std430, binding = 1) buffer B1 { uint v_count[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
bool cl_get_v_on(uint i) { return v_on[i] != 0u; }
void cl_set_v_on(uint i, bool x) { v_on[i] = x ? 1u : 0u; }
void f_flip(uint v_i) {
    cl_set_v_on(uint(v_i), (!cl_get_v_on(uint(v_i))));
    (v_count[v_i] += (cl_get_v_on(uint(v_i)) ? 1 : 0));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_flip(cl_i);
}
// b.add(..., twice, ...) at tests/gpu_store.c-l:60
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) buffer B0 { float v_a[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_twice(uint v_i) {
    (v_a[v_i] *= 2);
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_twice(cl_i);
}
// gpu.run(..., twice, ...) at tests/gpu_store.c-l:73
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) buffer B0 { float v_a[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_twice(uint v_i) {
    (v_a[v_i] *= 2);
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_twice(cl_i);
}
// gpu.run(..., twice, ...) at tests/gpu_store.c-l:76
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) buffer B0 { float v_a[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_twice(uint v_i) {
    (v_a[v_i] *= 2);
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_twice(cl_i);
}
