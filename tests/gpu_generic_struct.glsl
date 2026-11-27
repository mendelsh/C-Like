// gpu.run(..., step, ...) at tests/gpu_generic_struct.c-l:44
#version 450
layout(local_size_x = 64) in;
struct s_0 {
    float v_x;
};
layout(std430, binding = 0) buffer B0 { s_0 v_v[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float cl_pv_add_0;
} cl_p;
void cl_f_step_g_none_0(uint v_i, s_0 v_add) {
    float v_s = (v_v[v_i].v_x + v_add.v_x);
    for (uint v_j = 0; (v_j < uint(0)); (v_j++)) {
        (v_s += float(0));
    }
    (v_v[v_i].v_x = v_s);
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    cl_f_step_g_none_0(cl_i, s_0(cl_p.cl_pv_add_0));
}
// gpu.run(..., step, ...) at tests/gpu_generic_struct.c-l:44
#version 450
layout(local_size_x = 64) in;
struct s_0 {
    float v_w;
    float v_k;
};
struct s_1 {
    float v_x;
    float v_uv[2];
    s_0 v_extra;
};
layout(std430, binding = 0) buffer B0 { s_1 v_v[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float cl_pv_add_0;
    layout(offset = 8) float cl_pv_add_1_0;
    layout(offset = 12) float cl_pv_add_1_1;
    layout(offset = 16) float cl_pv_add_2_0;
    layout(offset = 20) float cl_pv_add_2_1;
} cl_p;
void cl_f_step_g_Skin_2(uint v_i, s_1 v_add) {
    float v_s = (v_v[v_i].v_x + v_add.v_x);
    for (uint v_j = 0; (v_j < uint(2)); (v_j++)) {
        (v_s += v_v[v_i].v_uv[v_j]);
    }
{
        (v_s += v_v[v_i].v_extra.v_w);
    }
    (v_v[v_i].v_x = v_s);
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    cl_f_step_g_Skin_2(cl_i, s_1(cl_p.cl_pv_add_0, float[2](cl_p.cl_pv_add_1_0, cl_p.cl_pv_add_1_1), s_0(cl_p.cl_pv_add_2_0, cl_p.cl_pv_add_2_1)));
}
// gpu.run(..., twice, ...) at tests/gpu_generic_struct.c-l:50
#version 450
layout(local_size_x = 64) in;
struct s_0 {
    float v_x;
};
layout(std430, binding = 0) buffer B0 { s_0 v_v[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_twice(uint v_i) {
    (v_v[v_i].v_x = (v_v[v_i].v_x * 2));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_twice(cl_i);
}
// gpu.draw(..., corner, ...) at tests/gpu_generic_struct.c-l:57 (each corner)
#version 450
struct s_0 {
    vec3 v_color;
    float v_extra;
    vec4 v_at;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
s_0 cl_f_corner_g_float(uint v_i) {
    float v_xs[3] = float[3]((-1), 1, (-1));
    float v_ys[3] = float[3]((-1), (-1), 1);
    s_0 v_c = s_0(vec3(0), float(0), vec4(0));
    (v_c.v_color = vec3(1, 0, 0));
{
        (v_c.v_extra = 0.5f);
    }
    (v_c.v_at = vec4(v_xs[v_i], v_ys[v_i], 0, 1));
    return v_c;
}

layout(location = 0) out vec3 cl_v_color;
layout(location = 1) out float cl_v_extra;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = cl_f_corner_g_float(cl_i);
    cl_v_color = cl_c.v_color;
    cl_v_extra = cl_c.v_extra;
    gl_Position = cl_c.v_at;
    gl_PointSize = 1.0;
}
// gpu.draw(..., paint, ...) at tests/gpu_generic_struct.c-l:57 (each pixel)
#version 450
struct s_0 {
    vec3 v_color;
    float v_extra;
    vec4 v_at;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
vec4 cl_f_paint_g_float(s_0 v_c) {
    float v_k = 1;
{
        (v_k = v_c.v_extra);
    }
    return vec4((v_c.v_color.x * v_k), 0, 0, 1);
}

layout(location = 0) in vec3 cl_v_color;
layout(location = 1) in float cl_v_extra;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_color = cl_v_color;
    cl_c.v_extra = cl_v_extra;
    cl_c.v_at = gl_FragCoord;
    cl_color = cl_f_paint_g_float(cl_c);
}
// gpu.draw(..., corner, ...) at tests/gpu_generic_struct.c-l:58 (each corner)
#version 450
struct s_0 {
    vec3 v_color;
    vec4 v_at;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
s_0 cl_f_corner_g_none(uint v_i) {
    float v_xs[3] = float[3]((-1), 1, (-1));
    float v_ys[3] = float[3]((-1), (-1), 1);
    s_0 v_c = s_0(vec3(0), vec4(0));
    (v_c.v_color = vec3(1, 0, 0));
    (v_c.v_at = vec4(v_xs[v_i], v_ys[v_i], 0, 1));
    return v_c;
}

layout(location = 0) out vec3 cl_v_color;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = cl_f_corner_g_none(cl_i);
    cl_v_color = cl_c.v_color;
    gl_Position = cl_c.v_at;
    gl_PointSize = 1.0;
}
// gpu.draw(..., paint, ...) at tests/gpu_generic_struct.c-l:58 (each pixel)
#version 450
struct s_0 {
    vec3 v_color;
    vec4 v_at;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
vec4 cl_f_paint_g_none(s_0 v_c) {
    float v_k = 1;
    return vec4((v_c.v_color.x * v_k), 0, 0, 1);
}

layout(location = 0) in vec3 cl_v_color;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_color = cl_v_color;
    cl_c.v_at = gl_FragCoord;
    cl_color = cl_f_paint_g_none(cl_c);
}
