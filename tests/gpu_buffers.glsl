// gpu.run(..., flags, ...) at tests/gpu_buffers.c-l:28
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { uint v_in[]; };
layout(std430, binding = 1) buffer B1 { uint v_out[]; };
layout(std430, binding = 2) buffer B2 { uint v_count[]; };
layout(std430, binding = 3) buffer B3 { int v_diff[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
bool cl_get_v_in(uint i) { return v_in[i] != 0u; }
bool cl_get_v_out(uint i) { return v_out[i] != 0u; }
void cl_set_v_out(uint i, bool x) { v_out[i] = x ? 1u : 0u; }
void f_flags(uint v_i) {
    cl_set_v_out(uint(v_i), ((!cl_get_v_in(uint(v_i))) || (v_i == 2)));
    (v_count[v_i] = (((v_count[v_i] * 3) + uint(v_in.length())) + uint(v_out.length())));
    (v_diff[v_i] = (v_diff[v_i] - (int(v_i) * 5)));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_flags(cl_i);
}
// gpu.run(..., mats, ...) at tests/gpu_buffers.c-l:48
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { float v_m[]; };
layout(std430, binding = 1) readonly buffer B1 { float v_v[]; };
layout(std430, binding = 2) buffer B2 { float v_out[]; };
layout(std430, binding = 3) buffer B3 { float v_mo[]; };
layout(std430, binding = 4) buffer B4 { float v_two[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
mat3 cl_get_v_m(uint i) { return mat3(v_m[9u * i], v_m[9u * i + 1u], v_m[9u * i + 2u], v_m[9u * i + 3u], v_m[9u * i + 4u], v_m[9u * i + 5u], v_m[9u * i + 6u], v_m[9u * i + 7u], v_m[9u * i + 8u]); }
vec3 cl_get_v_v(uint i) { return vec3(v_v[3u * i], v_v[3u * i + 1u], v_v[3u * i + 2u]); }
vec3 cl_get_v_out(uint i) { return vec3(v_out[3u * i], v_out[3u * i + 1u], v_out[3u * i + 2u]); }
void cl_set_v_out(uint i, vec3 x) { v_out[3u * i] = x.x; v_out[3u * i + 1u] = x.y; v_out[3u * i + 2u] = x.z; }
mat3 cl_get_v_mo(uint i) { return mat3(v_mo[9u * i], v_mo[9u * i + 1u], v_mo[9u * i + 2u], v_mo[9u * i + 3u], v_mo[9u * i + 4u], v_mo[9u * i + 5u], v_mo[9u * i + 6u], v_mo[9u * i + 7u], v_mo[9u * i + 8u]); }
void cl_set_v_mo(uint i, mat3 x) { v_mo[9u * i] = x[0].x; v_mo[9u * i + 1u] = x[0].y; v_mo[9u * i + 2u] = x[0].z; v_mo[9u * i + 3u] = x[1].x; v_mo[9u * i + 4u] = x[1].y; v_mo[9u * i + 5u] = x[1].z; v_mo[9u * i + 6u] = x[2].x; v_mo[9u * i + 7u] = x[2].y; v_mo[9u * i + 8u] = x[2].z; }
mat2x3 cl_get_v_two(uint i) { return mat2x3(v_two[6u * i], v_two[6u * i + 1u], v_two[6u * i + 2u], v_two[6u * i + 3u], v_two[6u * i + 4u], v_two[6u * i + 5u]); }
void cl_set_v_two(uint i, mat2x3 x) { v_two[6u * i] = x[0].x; v_two[6u * i + 1u] = x[0].y; v_two[6u * i + 2u] = x[0].z; v_two[6u * i + 3u] = x[1].x; v_two[6u * i + 4u] = x[1].y; v_two[6u * i + 5u] = x[1].z; }
void f_mats(uint v_i) {
    cl_set_v_out(uint(v_i), (cl_get_v_m(uint(v_i)) * cl_get_v_v(uint(v_i))));
    cl_set_v_mo(uint(v_i), matrixCompMult(cl_get_v_m(uint(v_i)), cl_get_v_m(uint(v_i))));
    if ((uint(v_mo.length() / 9) > 1)) {
        cl_set_v_mo(uint(v_i), (cl_get_v_mo(uint(v_i)) * 2.0f));
    }
    cl_set_v_two(uint(v_i), (cl_get_v_two(uint(v_i)) * float(((v_i + 1)))));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_mats(cl_i);
}
