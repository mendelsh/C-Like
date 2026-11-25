// gpu.run(..., place, ...) at tests/gpu_groups.c-l:20
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) buffer B0 { uint v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_place(uint v_i, uint v_li) {
    (v_out[v_i] = uint(v_li));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_place(cl_i, gl_LocalInvocationID.x);
}
// gpu.run(..., place, ...) at tests/gpu_groups.c-l:21
#version 450
layout(local_size_x = 256) in;
layout(std430, binding = 0) buffer B0 { uint v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_place(uint v_i, uint v_li) {
    (v_out[v_i] = uint(v_li));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_place(cl_i, gl_LocalInvocationID.x);
}
// gpu.run(..., place2, ...) at tests/gpu_groups.c-l:22
#version 450
layout(local_size_x = 16, local_size_y = 4) in;
layout(std430, binding = 0) buffer B0 { int v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint n_y;
    layout(offset = 8) uint v_w;
} cl_p;
void f_place2(uint v_x, uint v_y, int v_lx, int v_ly, uint v_w) {
    (v_out[((v_y * v_w) + v_x)] = ((v_lx * 100) + v_ly));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    uint cl_y = gl_GlobalInvocationID.y;
    if (cl_i >= cl_p.n || cl_y >= cl_p.n_y) return;
    f_place2(cl_i, cl_y, int(gl_LocalInvocationID.x), int(gl_LocalInvocationID.y), cl_p.v_w);
}
// b.add(..., place, ...) at tests/gpu_groups.c-l:24
#version 450
layout(local_size_x = 32) in;
layout(std430, binding = 0) buffer B0 { uint v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_place(uint v_i, uint v_li) {
    (v_out[v_i] = uint(v_li));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_place(cl_i, gl_LocalInvocationID.x);
}
