// gpu.draw(..., corner, ...) at tests/gpu_draw.c-l:50 (each corner)
#version 450
struct s_0 {
    vec3 v_color;
    vec4 v_at;
};
layout(std430, binding = 0) readonly buffer B0 { vec2 v_pos[]; };
layout(std430, binding = 1) readonly buffer B1 { float v_col[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
vec3 cl_get_v_col(uint i) { return vec3(v_col[3u * i], v_col[3u * i + 1u], v_col[3u * i + 2u]); }
s_0 f_corner(uint v_i) {
    return s_0(cl_get_v_col(uint(v_i)), vec4(v_pos[v_i].x, v_pos[v_i].y, 0, 1));
}

layout(location = 0) out vec3 cl_v_color;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = f_corner(cl_i);
    cl_v_color = cl_c.v_color;
    gl_Position = cl_c.v_at;
}
// gpu.draw(..., paint, ...) at tests/gpu_draw.c-l:50 (each pixel)
#version 450
struct s_0 {
    vec3 v_color;
    vec4 v_at;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
vec4 f_paint(s_0 v_c) {
    return vec4(v_c.v_color.x, v_c.v_color.y, v_c.v_color.z, 1);
}

layout(location = 0) in vec3 cl_v_color;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_color = cl_v_color;
    cl_c.v_at = gl_FragCoord;
    cl_color = f_paint(cl_c);
}
// gpu.draw(..., place, ...) at tests/gpu_draw.c-l:84 (each corner)
#version 450
layout(std430, binding = 0) readonly buffer B0 { vec2 v_pos[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
vec4 f_place(uint v_i) {
    return vec4(v_pos[v_i].x, v_pos[v_i].y, 0, 1);
}

void main() {
    uint cl_i = uint(gl_VertexIndex);
    vec4 cl_c = f_place(cl_i);
    gl_Position = cl_c;
}
// gpu.draw(..., checker, ...) at tests/gpu_draw.c-l:84 (each pixel)
#version 450
layout(std430, binding = 1) readonly buffer B1 { vec4 v_pal[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_alpha;
} cl_p;
vec4 f_checker(uint v_x, uint v_y, float v_alpha) {
    vec4 v_c = v_pal[((((v_x / 8) + (v_y / 8))) % 2)];
    (v_c.w = v_alpha);
    return v_c;
}

layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    vec4 cl_c;
    cl_c = gl_FragCoord;
    cl_color = f_checker(cl_i, cl_y, cl_p.v_alpha);
}
// gpu.draw(..., corner, ...) at tests/gpu_draw.c-l:95 (each corner)
#version 450
struct s_0 {
    vec3 v_color;
    vec4 v_at;
};
layout(std430, binding = 0) readonly buffer B0 { vec2 v_pos[]; };
layout(std430, binding = 1) readonly buffer B1 { float v_col[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
vec3 cl_get_v_col(uint i) { return vec3(v_col[3u * i], v_col[3u * i + 1u], v_col[3u * i + 2u]); }
s_0 f_corner(uint v_i) {
    return s_0(cl_get_v_col(uint(v_i)), vec4(v_pos[v_i].x, v_pos[v_i].y, 0, 1));
}

layout(location = 0) out vec3 cl_v_color;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = f_corner(cl_i);
    cl_v_color = cl_c.v_color;
    gl_Position = cl_c.v_at;
}
// gpu.draw(..., paint, ...) at tests/gpu_draw.c-l:95 (each pixel)
#version 450
struct s_0 {
    vec3 v_color;
    vec4 v_at;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
vec4 f_paint(s_0 v_c) {
    return vec4(v_c.v_color.x, v_c.v_color.y, v_c.v_color.z, 1);
}

layout(location = 0) in vec3 cl_v_color;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_color = cl_v_color;
    cl_c.v_at = gl_FragCoord;
    cl_color = f_paint(cl_c);
}
// gpu.draw(..., corner, ...) at tests/gpu_draw.c-l:97 (each corner)
#version 450
struct s_0 {
    vec3 v_color;
    vec4 v_at;
};
layout(std430, binding = 0) readonly buffer B0 { vec2 v_pos[]; };
layout(std430, binding = 1) readonly buffer B1 { float v_col[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
vec3 cl_get_v_col(uint i) { return vec3(v_col[3u * i], v_col[3u * i + 1u], v_col[3u * i + 2u]); }
s_0 f_corner(uint v_i) {
    return s_0(cl_get_v_col(uint(v_i)), vec4(v_pos[v_i].x, v_pos[v_i].y, 0, 1));
}

layout(location = 0) out vec3 cl_v_color;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = f_corner(cl_i);
    cl_v_color = cl_c.v_color;
    gl_Position = cl_c.v_at;
}
// gpu.draw(..., paint, ...) at tests/gpu_draw.c-l:97 (each pixel)
#version 450
struct s_0 {
    vec3 v_color;
    vec4 v_at;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
vec4 f_paint(s_0 v_c) {
    return vec4(v_c.v_color.x, v_c.v_color.y, v_c.v_color.z, 1);
}

layout(location = 0) in vec3 cl_v_color;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_color = cl_v_color;
    cl_c.v_at = gl_FragCoord;
    cl_color = f_paint(cl_c);
}
