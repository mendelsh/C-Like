// gpu.add(..., blur, ...) at tests/gpu_batch.c-l:52
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { float v_in[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_blur(uint v_i) {
    uint v_lo = ((v_i > 0) ? (v_i - 1) : 0);
    uint v_hi = (((v_i + 1) < uint(v_in.length())) ? (v_i + 1) : v_i);
    (v_out[v_i] = ((((v_in[v_lo] + v_in[v_i]) + v_in[v_hi])) / 3));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_blur(cl_i);
}
// b.add(..., sharpen, ...) at tests/gpu_batch.c-l:53
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { float v_in[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_k;
} cl_p;
void f_sharpen(uint v_i, float v_k) {
    (v_out[v_i] = ((v_in[v_i] * v_k) - (((v_i > 0) ? v_in[(v_i - 1)] : 0))));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_sharpen(cl_i, cl_p.v_k);
}
// b.add(..., scale, ...) at tests/gpu_batch.c-l:55
#version 450
layout(local_size_x = 8, local_size_y = 8) in;
layout(std430, binding = 0) buffer B0 { float v_m[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint n_y;
    layout(offset = 8) uint v_w;
    layout(offset = 12) float v_by;
} cl_p;
void f_scale(uint v_x, uint v_y, uint v_w, float v_by) {
    (v_m[((v_y * v_w) + v_x)] *= v_by);
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    uint cl_y = gl_GlobalInvocationID.y;
    if (cl_i >= cl_p.n || cl_y >= cl_p.n_y) return;
    f_scale(cl_i, cl_y, cl_p.v_w, cl_p.v_by);
}
// gpu.add(..., blur, ...) at tests/gpu_batch.c-l:81
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { float v_in[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_blur(uint v_i) {
    uint v_lo = ((v_i > 0) ? (v_i - 1) : 0);
    uint v_hi = (((v_i + 1) < uint(v_in.length())) ? (v_i + 1) : v_i);
    (v_out[v_i] = ((((v_in[v_lo] + v_in[v_i]) + v_in[v_hi])) / 3));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_blur(cl_i);
}
// gpu.add(..., blur, ...) at tests/gpu_batch.c-l:83
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { float v_in[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_blur(uint v_i) {
    uint v_lo = ((v_i > 0) ? (v_i - 1) : 0);
    uint v_hi = (((v_i + 1) < uint(v_in.length())) ? (v_i + 1) : v_i);
    (v_out[v_i] = ((((v_in[v_lo] + v_in[v_i]) + v_in[v_hi])) / 3));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_blur(cl_i);
}
// gpu.add(..., blur, ...) at tests/gpu_batch.c-l:89
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { float v_in[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_blur(uint v_i) {
    uint v_lo = ((v_i > 0) ? (v_i - 1) : 0);
    uint v_hi = (((v_i + 1) < uint(v_in.length())) ? (v_i + 1) : v_i);
    (v_out[v_i] = ((((v_in[v_lo] + v_in[v_i]) + v_in[v_hi])) / 3));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_blur(cl_i);
}
// gpu.add(..., blur, ...) at tests/gpu_batch.c-l:90
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { float v_in[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_blur(uint v_i) {
    uint v_lo = ((v_i > 0) ? (v_i - 1) : 0);
    uint v_hi = (((v_i + 1) < uint(v_in.length())) ? (v_i + 1) : v_i);
    (v_out[v_i] = ((((v_in[v_lo] + v_in[v_i]) + v_in[v_hi])) / 3));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_blur(cl_i);
}
// gpu.add(..., blur, ...) at tests/gpu_batch.c-l:99
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { float v_in[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_blur(uint v_i) {
    uint v_lo = ((v_i > 0) ? (v_i - 1) : 0);
    uint v_hi = (((v_i + 1) < uint(v_in.length())) ? (v_i + 1) : v_i);
    (v_out[v_i] = ((((v_in[v_lo] + v_in[v_i]) + v_in[v_hi])) / 3));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_blur(cl_i);
}
// b.add(..., blur, ...) at tests/gpu_batch.c-l:112
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { float v_in[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_blur(uint v_i) {
    uint v_lo = ((v_i > 0) ? (v_i - 1) : 0);
    uint v_hi = (((v_i + 1) < uint(v_in.length())) ? (v_i + 1) : v_i);
    (v_out[v_i] = ((((v_in[v_lo] + v_in[v_i]) + v_in[v_hi])) / 3));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_blur(cl_i);
}
// b.add(..., blur, ...) at tests/gpu_batch.c-l:120
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { float v_in[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_blur(uint v_i) {
    uint v_lo = ((v_i > 0) ? (v_i - 1) : 0);
    uint v_hi = (((v_i + 1) < uint(v_in.length())) ? (v_i + 1) : v_i);
    (v_out[v_i] = ((((v_in[v_lo] + v_in[v_i]) + v_in[v_hi])) / 3));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_blur(cl_i);
}
