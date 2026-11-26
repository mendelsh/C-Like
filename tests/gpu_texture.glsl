// gpu.draw(..., corner, ...) at tests/gpu_texture.c-l:76 (each corner)
#version 450
struct s_0 {
    vec4 v_at;
    vec2 v_uv;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_scale;
} cl_p;
const float c_xs[6] = float[6]((-1), 1, 1, (-1), 1, (-1));
const float c_ys[6] = float[6](1, 1, (-1), 1, (-1), (-1));
s_0 f_corner(uint v_i, float v_scale) {
    s_0 v_c = s_0(vec4(0), vec2(0));
    (v_c.v_at = vec4(c_xs[v_i], c_ys[v_i], 0, 1));
    (v_c.v_uv = vec2(((((c_xs[v_i] + 1)) / 2) * v_scale), ((((1 - c_ys[v_i])) / 2) * v_scale)));
    return v_c;
}

layout(location = 0) out vec2 cl_v_uv;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = f_corner(cl_i, cl_p.v_scale);
    gl_Position = cl_c.v_at;
    cl_v_uv = cl_c.v_uv;
    gl_PointSize = 1.0;
}
// gpu.draw(..., paint, ...) at tests/gpu_texture.c-l:76 (each pixel)
#version 450
struct s_0 {
    vec4 v_at;
    vec2 v_uv;
};
layout(binding = 0) uniform sampler2D v_t;
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
vec4 f_paint(s_0 v_c, sampler2D v_t) {
    return textureLod(v_t, v_c.v_uv, 0.0);
}

layout(location = 0) in vec2 cl_v_uv;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_at = gl_FragCoord;
    cl_c.v_uv = cl_v_uv;
    cl_color = f_paint(cl_c, v_t);
}
// gpu.run(..., probe, ...) at tests/gpu_texture.c-l:94
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { vec2 v_uv[]; };
layout(binding = 1) uniform sampler2D v_t;
layout(std430, binding = 2) buffer B2 { vec4 v_out[]; };
layout(std430, binding = 3) buffer B3 { uint v_size[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_probe(uint v_i, sampler2D v_t) {
    (v_out[v_i] = textureLod(v_t, v_uv[v_i], 0.0));
    if ((v_i == 0)) {
        (v_size[0] = ((uint(textureSize(v_t, 0).x) * 1000) + uint(textureSize(v_t, 0).y)));
    }
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_probe(cl_i, v_t);
}
// gpu.draw(..., corner, ...) at tests/gpu_texture.c-l:111 (each corner)
#version 450
struct s_0 {
    vec4 v_at;
    vec2 v_uv;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_scale;
} cl_p;
const float c_xs[6] = float[6]((-1), 1, 1, (-1), 1, (-1));
const float c_ys[6] = float[6](1, 1, (-1), 1, (-1), (-1));
s_0 f_corner(uint v_i, float v_scale) {
    s_0 v_c = s_0(vec4(0), vec2(0));
    (v_c.v_at = vec4(c_xs[v_i], c_ys[v_i], 0, 1));
    (v_c.v_uv = vec2(((((c_xs[v_i] + 1)) / 2) * v_scale), ((((1 - c_ys[v_i])) / 2) * v_scale)));
    return v_c;
}

layout(location = 0) out vec2 cl_v_uv;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = f_corner(cl_i, cl_p.v_scale);
    gl_Position = cl_c.v_at;
    cl_v_uv = cl_c.v_uv;
    gl_PointSize = 1.0;
}
// gpu.draw(..., paint, ...) at tests/gpu_texture.c-l:111 (each pixel)
#version 450
struct s_0 {
    vec4 v_at;
    vec2 v_uv;
};
layout(binding = 0) uniform sampler2D v_t;
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
vec4 f_paint(s_0 v_c, sampler2D v_t) {
    return textureLod(v_t, v_c.v_uv, 0.0);
}

layout(location = 0) in vec2 cl_v_uv;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_at = gl_FragCoord;
    cl_c.v_uv = cl_v_uv;
    cl_color = f_paint(cl_c, v_t);
}
