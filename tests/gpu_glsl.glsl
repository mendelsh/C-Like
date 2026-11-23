// gpu.run(..., ints, ...) at tests/gpu_glsl.c-l:118
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { int v_in[]; };
layout(std430, binding = 1) buffer B1 { int v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
const int c_LIMIT = 100;
int f_collatz(int v_x) {
    int v_steps = 0;
    while (((v_x != 1) && (v_steps < c_LIMIT))) {
        (v_x = (bool((v_x % 2)) ? ((3 * v_x) + 1) : (v_x / 2)));
        (v_steps++);
    }
    return v_steps;
}

int f_kind(int v_x) {
    int v_r = 0;
    switch ((v_x % 3)) {
    case 0:
        (v_r = 10);
        break;
    case 1:
        (v_r = 20);
        break;
    default:
        (v_r = 30);
        break;
    }
    do {
        (v_r--);
    }
    while ((v_r > 25));
    return v_r;
}

void f_ints(int v_i) {
    int v_flag = (v_in[v_i] & 1);
    if (bool(v_flag)) {
        (v_out[v_i] = f_collatz(v_in[v_i]));
    }
    else {
        (v_out[v_i] = f_kind(v_in[v_i]));
    }
    if (((!bool(v_flag)) && (v_i > 0))) {
        (v_out[v_i] += 1);
    }
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_ints(int(cl_i));
}
// gpu.run(..., blur, ...) at tests/gpu_glsl.c-l:125
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { float v_in[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
const float c_WEIGHTS[3] = float[3](0.25f, 0.5f, 0.25f);
void f_blur(uint v_i) {
    float v_sum = 0;
    float v_taps[3] = float[3](0, 0, 0);
    for (uint v_k = 0; (v_k < 3); (v_k++)) {
        uint v_j = (((v_i + v_k) > 0) ? ((v_i + v_k) - 1) : 0);
        if ((v_j >= uint(v_in.length()))) {
            (v_j = (uint(v_in.length()) - 1));
        }
        (v_taps[v_k] = (v_in[v_j] * c_WEIGHTS[v_k]));
        (v_sum += v_taps[v_k]);
    }
    (v_out[v_i] = max((v_sum), (0.0f)));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_blur(cl_i);
}
// gpu.run(..., shade, ...) at tests/gpu_glsl.c-l:131
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { float v_normal[]; };
layout(std430, binding = 1) buffer B1 { vec4 v_color[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 16) vec3 v_light;
    layout(offset = 28) float v_gain;
    layout(offset = 32) bool v_flip;
} cl_p;
vec3 cl_get_v_normal(uint i) { return vec3(v_normal[3u * i], v_normal[3u * i + 1u], v_normal[3u * i + 2u]); }
void f_shade(uint v_i, vec3 v_light, float v_gain, bool v_flip) {
    vec3 v_n = normalize(cl_get_v_normal(uint(v_i)));
    float v_d = dot(v_n, v_light);
    if (v_flip) {
        (v_d = (-v_d));
    }
    vec3 v_c = clamp((vec3(v_d, v_d, v_d) * v_gain), 0, 1);
    (v_color[v_i].xyz = v_c);
    (v_color[v_i].w = ((v_n == v_light) ? 1.0f : 0.5f));
    (v_color[v_i].x = abs((v_c.x - length(v_n))));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_shade(cl_i, cl_p.v_light, cl_p.v_gain, cl_p.v_flip);
}
// gpu.run(..., transform, ...) at tests/gpu_glsl.c-l:137
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { vec4 v_in[]; };
layout(std430, binding = 1) buffer B1 { vec4 v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 16) mat4 v_m;
} cl_p;
void f_transform(uint v_i, mat4 v_m) {
    mat4 v_twice = matrixCompMult(v_m, v_m);
    (v_out[v_i] = (((v_twice * v_in[v_i])) + ((v_m * v_in[v_i]))));
    (v_out[v_i].y = float(v_i));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_transform(cl_i, cl_p.v_m);
}
// gpu.run(..., move, ...) at tests/gpu_glsl.c-l:143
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
void f_move(uint v_i, float v_dt) {
    cl_set_v_pos(uint(v_i), cl_get_v_pos(uint(v_i)) + ((cl_get_v_vel(uint(v_i)) * v_dt)));
    (v_pos[3u * uint(v_i) + 1u] = floor(cl_get_v_pos(uint(v_i)).y));
    if ((cl_get_v_pos(uint(v_i)).z < 0)) {
        cl_set_v_pos(uint(v_i), vec3(cl_get_v_pos(uint(v_i)).x, cl_get_v_pos(uint(v_i)).y, 0));
    }
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_move(cl_i, cl_p.v_dt);
}
// gpu.run(..., diag, ...) at tests/gpu_glsl.c-l:148
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) buffer B0 { float v_m[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint v_w;
} cl_p;
void f_diag(uint v_row, uint v_col, uint v_w) {
    (v_m[((v_row * v_w) + v_col)] = 1);
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_diag(cl_i, cl_i, cl_p.v_w);
}
// gpu.run(..., count, ...) at tests/gpu_glsl.c-l:153
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) buffer B0 { int v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_count(int v_i) {
    (v_out[v_i] = (v_i * 2));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_count(int(cl_i));
}
