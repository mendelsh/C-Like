// gpu.draw(..., plain_corner, ...) at tests/gpu_draw_generic.c-l:58 (each corner)
#version 450
struct s_0 {
    vec4 v_at;
    vec3 v_color;
};
layout(std430, binding = 0) readonly buffer B0 { vec2 v_pos[]; };
layout(std430, binding = 1) readonly buffer B1 { float v_col[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
vec3 cl_get_v_col(uint i) { return vec3(v_col[3u * i], v_col[3u * i + 1u], v_col[3u * i + 2u]); }
s_0 f_plain_corner(uint v_i) {
    return s_0(vec4(v_pos[v_i].x, v_pos[v_i].y, 0, 1), cl_get_v_col(uint(v_i)));
}

layout(location = 0) out vec3 cl_v_color;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = f_plain_corner(cl_i);
    gl_Position = cl_c.v_at;
    cl_v_color = cl_c.v_color;
    gl_PointSize = 1.0;
}
// gpu.draw(..., plain_paint, ...) at tests/gpu_draw_generic.c-l:58 (each pixel)
#version 450
struct s_0 {
    vec4 v_at;
    vec3 v_color;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
vec4 f_plain_paint(s_0 v_p) {
    return vec4(v_p.v_color.x, v_p.v_color.y, v_p.v_color.z, 1);
}

layout(location = 0) in vec3 cl_v_color;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_at = gl_FragCoord;
    cl_c.v_color = cl_v_color;
    cl_color = f_plain_paint(cl_c);
}
// gpu.draw(..., corner, ...) at tests/gpu_draw_generic.c-l:62 (each corner)
#version 450
struct s_0 {
    vec4 v_at;
    vec3 v_color;
};
layout(std430, binding = 0) readonly buffer B0 { float v_xy[]; };
layout(std430, binding = 1) readonly buffer B1 { float v_col[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_scale;
} cl_p;
vec3 cl_get_v_col(uint i) { return vec3(v_col[3u * i], v_col[3u * i + 1u], v_col[3u * i + 2u]); }
s_0 cl_f_corner_g_float(uint v_i, float v_scale) {
    return s_0(vec4((float(v_xy[(2 * v_i)]) * v_scale), (float(v_xy[((2 * v_i) + 1)]) * v_scale), 0, 1), cl_get_v_col(uint(v_i)));
}

layout(location = 0) out vec3 cl_v_color;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = cl_f_corner_g_float(cl_i, cl_p.v_scale);
    gl_Position = cl_c.v_at;
    cl_v_color = cl_c.v_color;
    gl_PointSize = 1.0;
}
// gpu.draw(..., paint, ...) at tests/gpu_draw_generic.c-l:62 (each pixel)
#version 450
struct s_0 {
    vec4 v_at;
    vec3 v_color;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
vec4 cl_f_paint_g_Point(s_0 v_p) {
    return vec4(v_p.v_color.x, v_p.v_color.y, v_p.v_color.z, 1);
}

layout(location = 0) in vec3 cl_v_color;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_at = gl_FragCoord;
    cl_c.v_color = cl_v_color;
    cl_color = cl_f_paint_g_Point(cl_c);
}
// gpu.draw(..., corner, ...) at tests/gpu_draw_generic.c-l:67 (each corner)
#version 450
struct s_0 {
    vec4 v_at;
    vec3 v_color;
};
layout(std430, binding = 0) readonly buffer B0 { int v_xy[]; };
layout(std430, binding = 1) readonly buffer B1 { float v_col[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_scale;
} cl_p;
vec3 cl_get_v_col(uint i) { return vec3(v_col[3u * i], v_col[3u * i + 1u], v_col[3u * i + 2u]); }
s_0 cl_f_corner_g_int(uint v_i, float v_scale) {
    return s_0(vec4((float(v_xy[(2 * v_i)]) * v_scale), (float(v_xy[((2 * v_i) + 1)]) * v_scale), 0, 1), cl_get_v_col(uint(v_i)));
}

layout(location = 0) out vec3 cl_v_color;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = cl_f_corner_g_int(cl_i, cl_p.v_scale);
    gl_Position = cl_c.v_at;
    cl_v_color = cl_c.v_color;
    gl_PointSize = 1.0;
}
// gpu.draw(..., paint, ...) at tests/gpu_draw_generic.c-l:67 (each pixel)
#version 450
struct s_0 {
    vec4 v_at;
    vec3 v_color;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
vec4 cl_f_paint_g_Point(s_0 v_p) {
    return vec4(v_p.v_color.x, v_p.v_color.y, v_p.v_color.z, 1);
}

layout(location = 0) in vec3 cl_v_color;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_at = gl_FragCoord;
    cl_c.v_color = cl_v_color;
    cl_color = cl_f_paint_g_Point(cl_c);
}
// gpu.draw(..., corner, ...) at tests/gpu_draw_generic.c-l:72 (each corner)
#version 450
struct s_0 {
    vec4 v_at;
    vec3 v_color;
};
layout(std430, binding = 0) readonly buffer B0 { float v_xy[]; };
layout(std430, binding = 1) readonly buffer B1 { float v_col[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_scale;
} cl_p;
vec3 cl_get_v_col(uint i) { return vec3(v_col[3u * i], v_col[3u * i + 1u], v_col[3u * i + 2u]); }
s_0 cl_f_corner_g_float(uint v_i, float v_scale) {
    return s_0(vec4((float(v_xy[(2 * v_i)]) * v_scale), (float(v_xy[((2 * v_i) + 1)]) * v_scale), 0, 1), cl_get_v_col(uint(v_i)));
}

layout(location = 0) out vec3 cl_v_color;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = cl_f_corner_g_float(cl_i, cl_p.v_scale);
    gl_Position = cl_c.v_at;
    cl_v_color = cl_c.v_color;
    gl_PointSize = 1.0;
}
// gpu.draw(..., paint, ...) at tests/gpu_draw_generic.c-l:72 (each pixel)
#version 450
struct s_0 {
    vec4 v_at;
    vec3 v_color;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
vec4 cl_f_paint_g_Point(s_0 v_p) {
    return vec4(v_p.v_color.x, v_p.v_color.y, v_p.v_color.z, 1);
}

layout(location = 0) in vec3 cl_v_color;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_at = gl_FragCoord;
    cl_c.v_color = cl_v_color;
    cl_color = cl_f_paint_g_Point(cl_c);
}
// gpu.draw(..., corner, ...) at tests/gpu_draw_generic.c-l:80 (each corner)
#version 450
struct s_0 {
    vec4 v_at;
    vec3 v_color;
};
layout(std430, binding = 0) readonly buffer B0 { int v_xy[]; };
layout(std430, binding = 1) readonly buffer B1 { float v_col[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_scale;
} cl_p;
vec3 cl_get_v_col(uint i) { return vec3(v_col[3u * i], v_col[3u * i + 1u], v_col[3u * i + 2u]); }
s_0 cl_f_corner_g_int(uint v_i, float v_scale) {
    return s_0(vec4((float(v_xy[(2 * v_i)]) * v_scale), (float(v_xy[((2 * v_i) + 1)]) * v_scale), 0, 1), cl_get_v_col(uint(v_i)));
}

layout(location = 0) out vec3 cl_v_color;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = cl_f_corner_g_int(cl_i, cl_p.v_scale);
    gl_Position = cl_c.v_at;
    cl_v_color = cl_c.v_color;
    gl_PointSize = 1.0;
}
// gpu.draw(..., dim, ...) at tests/gpu_draw_generic.c-l:80 (each pixel)
#version 450
struct s_0 {
    vec4 v_at;
    vec3 v_color;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
float cl_f_half_g_float(float v_x) {
    return (v_x * 0.5f);
}

vec4 cl_f_dim_g_Point(uint v_x, s_0 v_p) {
    vec3 v_color = v_p.v_color;
    vec3 v_c = (bool((v_x % 2)) ? v_color : (v_color * cl_f_half_g_float(1.0f)));
    return vec4(v_c.x, v_c.y, v_c.z, cl_f_half_g_float(2.0f));
}

layout(location = 0) in vec3 cl_v_color;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_at = gl_FragCoord;
    cl_c.v_color = cl_v_color;
    cl_color = cl_f_dim_g_Point(cl_i, cl_c);
}
// gpu.draw(..., plain_corner, ...) at tests/gpu_draw_generic.c-l:81 (each corner)
#version 450
struct s_0 {
    vec4 v_at;
    vec3 v_color;
};
layout(std430, binding = 0) readonly buffer B0 { vec2 v_pos[]; };
layout(std430, binding = 1) readonly buffer B1 { float v_col[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
vec3 cl_get_v_col(uint i) { return vec3(v_col[3u * i], v_col[3u * i + 1u], v_col[3u * i + 2u]); }
s_0 f_plain_corner(uint v_i) {
    return s_0(vec4(v_pos[v_i].x, v_pos[v_i].y, 0, 1), cl_get_v_col(uint(v_i)));
}

layout(location = 0) out vec3 cl_v_color;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = f_plain_corner(cl_i);
    gl_Position = cl_c.v_at;
    cl_v_color = cl_c.v_color;
    gl_PointSize = 1.0;
}
// gpu.draw(..., plain_dim, ...) at tests/gpu_draw_generic.c-l:81 (each pixel)
#version 450
struct s_0 {
    vec4 v_at;
    vec3 v_color;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
vec4 f_plain_dim(uint v_x, s_0 v_p) {
    vec3 v_c = (bool((v_x % 2)) ? v_p.v_color : (v_p.v_color * 0.5f));
    return vec4(v_c.x, v_c.y, v_c.z, 1);
}

layout(location = 0) in vec3 cl_v_color;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_at = gl_FragCoord;
    cl_c.v_color = cl_v_color;
    cl_color = f_plain_dim(cl_i, cl_c);
}
