// gpu.run(..., blur, ...) at tests/gpu_2d.c-l:44
#version 450
layout(local_size_x = 8, local_size_y = 8) in;
layout(std430, binding = 0) readonly buffer B0 { float v_in[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint n_y;
    layout(offset = 8) uint v_w;
    layout(offset = 12) uint v_h;
} cl_p;
void f_blur(uint v_x, uint v_y, uint v_w, uint v_h) {
    float v_sum = 0;
    for (int v_dy = (-1); (v_dy <= 1); (v_dy++)) {
        for (int v_dx = (-1); (v_dx <= 1); (v_dx++)) {
            int v_sx = (int(v_x) + v_dx);
            int v_sy = (int(v_y) + v_dy);
            if ((v_sx < 0)) {
                (v_sx = 0);
            }
            if ((v_sy < 0)) {
                (v_sy = 0);
            }
            if ((v_sx >= int(v_w))) {
                (v_sx = (int(v_w) - 1));
            }
            if ((v_sy >= int(v_h))) {
                (v_sy = (int(v_h) - 1));
            }
            (v_sum += v_in[((uint(v_sy) * v_w) + uint(v_sx))]);
        }
    }
    (v_out[((v_y * v_w) + v_x)] = (v_sum / 9));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    uint cl_y = gl_GlobalInvocationID.y;
    if (cl_i >= cl_p.n || cl_y >= cl_p.n_y) return;
    f_blur(cl_i, cl_y, cl_p.v_w, cl_p.v_h);
}
// gpu.run(..., cells, ...) at tests/gpu_2d.c-l:54
#version 450
layout(local_size_x = 4, local_size_y = 4, local_size_z = 4) in;
layout(std430, binding = 0) buffer B0 { int v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint n_y;
    layout(offset = 8) uint n_z;
    layout(offset = 12) int v_w;
    layout(offset = 16) int v_h;
} cl_p;
void f_cells(int v_z, int v_x, int v_y, int v_w, int v_h) {
    (v_out[(((((v_z * v_h) + v_y)) * v_w) + v_x)] = ((v_x + (100 * v_y)) + (10000 * v_z)));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    uint cl_y = gl_GlobalInvocationID.y;
    uint cl_z = gl_GlobalInvocationID.z;
    if (cl_i >= cl_p.n || cl_y >= cl_p.n_y || cl_z >= cl_p.n_z) return;
    f_cells(int(cl_z), int(cl_i), int(cl_y), cl_p.v_w, cl_p.v_h);
}
// gpu.run(..., diag, ...) at tests/gpu_2d.c-l:66
#version 450
layout(local_size_x = 8, local_size_y = 8) in;
layout(std430, binding = 0) buffer B0 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint n_y;
    layout(offset = 8) uint v_w;
} cl_p;
void f_diag(uint v_i, uint v_j, uint v_k, uint v_w) {
    (v_out[((v_j * v_w) + v_i)] = float(((v_i == v_k))));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    uint cl_y = gl_GlobalInvocationID.y;
    if (cl_i >= cl_p.n || cl_y >= cl_p.n_y) return;
    f_diag(cl_i, cl_y, cl_i, cl_p.v_w);
}
// gpu.run(..., diag, ...) at tests/gpu_2d.c-l:75
#version 450
layout(local_size_x = 8, local_size_y = 8) in;
layout(std430, binding = 0) buffer B0 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint n_y;
    layout(offset = 8) uint v_w;
} cl_p;
void f_diag(uint v_i, uint v_j, uint v_k, uint v_w) {
    (v_out[((v_j * v_w) + v_i)] = float(((v_i == v_k))));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    uint cl_y = gl_GlobalInvocationID.y;
    if (cl_i >= cl_p.n || cl_y >= cl_p.n_y) return;
    f_diag(cl_i, cl_y, cl_i, cl_p.v_w);
}
