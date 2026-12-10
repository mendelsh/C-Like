// gpu.draw(..., quad, ...) at tests/gpu_formats.c-l:26 (each corner)
#version 450
struct s_0 {
    vec2 v_uv;
    vec4 v_at;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
s_0 f_quad(uint v_i) {
    float v_xs[6] = float[6]((-1), 1, 1, (-1), 1, (-1));
    float v_ys[6] = float[6]((-1), (-1), 1, (-1), 1, 1);
    s_0 v_q = s_0(vec2((((v_xs[v_i] + 1)) / 2), (((1 - v_ys[v_i])) / 2)), vec4(v_xs[v_i], v_ys[v_i], 0, 1));
    return v_q;
}

layout(location = 0) out vec2 cl_v_uv;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = f_quad(cl_i);
    cl_v_uv = cl_c.v_uv;
    gl_Position = cl_c.v_at;
    gl_PointSize = 1.0;
}
// gpu.draw(..., show, ...) at tests/gpu_formats.c-l:26 (each pixel)
#version 450
struct s_0 {
    vec2 v_uv;
    vec4 v_at;
};
layout(binding = 0) uniform sampler2D v_t;
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_k;
} cl_p;
vec4 f_show(s_0 v_q, sampler2D v_t, float v_k) {
    return (texture(v_t, v_q.v_uv) * v_k);
}

layout(location = 0) in vec2 cl_v_uv;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_uv = cl_v_uv;
    cl_c.v_at = gl_FragCoord;
    cl_color = f_show(cl_c, v_t, cl_p.v_k);
    if (cl_p.n == 0u) cl_color = vec4(0);
}
// gpu.draw(..., quad, ...) at tests/gpu_formats.c-l:28 (each corner)
#version 450
struct s_0 {
    vec2 v_uv;
    vec4 v_at;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
s_0 f_quad(uint v_i) {
    float v_xs[6] = float[6]((-1), 1, 1, (-1), 1, (-1));
    float v_ys[6] = float[6]((-1), (-1), 1, (-1), 1, 1);
    s_0 v_q = s_0(vec2((((v_xs[v_i] + 1)) / 2), (((1 - v_ys[v_i])) / 2)), vec4(v_xs[v_i], v_ys[v_i], 0, 1));
    return v_q;
}

layout(location = 0) out vec2 cl_v_uv;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = f_quad(cl_i);
    cl_v_uv = cl_c.v_uv;
    gl_Position = cl_c.v_at;
    gl_PointSize = 1.0;
}
// gpu.draw(..., show, ...) at tests/gpu_formats.c-l:28 (each pixel)
#version 450
struct s_0 {
    vec2 v_uv;
    vec4 v_at;
};
layout(binding = 0) uniform sampler2D v_t;
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_k;
} cl_p;
vec4 f_show(s_0 v_q, sampler2D v_t, float v_k) {
    return (texture(v_t, v_q.v_uv) * v_k);
}

layout(location = 0) in vec2 cl_v_uv;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_uv = cl_v_uv;
    cl_c.v_at = gl_FragCoord;
    cl_color = f_show(cl_c, v_t, cl_p.v_k);
    if (cl_p.n == 0u) cl_color = vec4(0);
}
// gpu.draw(..., quad, ...) at tests/gpu_formats.c-l:37 (each corner)
#version 450
struct s_0 {
    vec2 v_uv;
    vec4 v_at;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
s_0 f_quad(uint v_i) {
    float v_xs[6] = float[6]((-1), 1, 1, (-1), 1, (-1));
    float v_ys[6] = float[6]((-1), (-1), 1, (-1), 1, 1);
    s_0 v_q = s_0(vec2((((v_xs[v_i] + 1)) / 2), (((1 - v_ys[v_i])) / 2)), vec4(v_xs[v_i], v_ys[v_i], 0, 1));
    return v_q;
}

layout(location = 0) out vec2 cl_v_uv;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = f_quad(cl_i);
    cl_v_uv = cl_c.v_uv;
    gl_Position = cl_c.v_at;
    gl_PointSize = 1.0;
}
// gpu.draw(..., value, ...) at tests/gpu_formats.c-l:37 (each pixel)
#version 450
struct s_0 {
    vec2 v_uv;
    vec4 v_at;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_v;
} cl_p;
vec4 f_value(s_0 v_q, float v_v) {
    return vec4(v_v, v_v, v_v, 1);
}

layout(location = 0) in vec2 cl_v_uv;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_uv = cl_v_uv;
    cl_c.v_at = gl_FragCoord;
    cl_color = f_value(cl_c, cl_p.v_v);
    if (cl_p.n == 0u) cl_color = vec4(0);
}
// gpu.draw(..., quad, ...) at tests/gpu_formats.c-l:38 (each corner)
#version 450
struct s_0 {
    vec2 v_uv;
    vec4 v_at;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
s_0 f_quad(uint v_i) {
    float v_xs[6] = float[6]((-1), 1, 1, (-1), 1, (-1));
    float v_ys[6] = float[6]((-1), (-1), 1, (-1), 1, 1);
    s_0 v_q = s_0(vec2((((v_xs[v_i] + 1)) / 2), (((1 - v_ys[v_i])) / 2)), vec4(v_xs[v_i], v_ys[v_i], 0, 1));
    return v_q;
}

layout(location = 0) out vec2 cl_v_uv;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = f_quad(cl_i);
    cl_v_uv = cl_c.v_uv;
    gl_Position = cl_c.v_at;
    gl_PointSize = 1.0;
}
// gpu.draw(..., show, ...) at tests/gpu_formats.c-l:38 (each pixel)
#version 450
struct s_0 {
    vec2 v_uv;
    vec4 v_at;
};
layout(binding = 0) uniform sampler2D v_t;
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_k;
} cl_p;
vec4 f_show(s_0 v_q, sampler2D v_t, float v_k) {
    return (texture(v_t, v_q.v_uv) * v_k);
}

layout(location = 0) in vec2 cl_v_uv;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_uv = cl_v_uv;
    cl_c.v_at = gl_FragCoord;
    cl_color = f_show(cl_c, v_t, cl_p.v_k);
    if (cl_p.n == 0u) cl_color = vec4(0);
}
// gpu.draw(..., quad, ...) at tests/gpu_formats.c-l:40 (each corner)
#version 450
struct s_0 {
    vec2 v_uv;
    vec4 v_at;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
s_0 f_quad(uint v_i) {
    float v_xs[6] = float[6]((-1), 1, 1, (-1), 1, (-1));
    float v_ys[6] = float[6]((-1), (-1), 1, (-1), 1, 1);
    s_0 v_q = s_0(vec2((((v_xs[v_i] + 1)) / 2), (((1 - v_ys[v_i])) / 2)), vec4(v_xs[v_i], v_ys[v_i], 0, 1));
    return v_q;
}

layout(location = 0) out vec2 cl_v_uv;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = f_quad(cl_i);
    cl_v_uv = cl_c.v_uv;
    gl_Position = cl_c.v_at;
    gl_PointSize = 1.0;
}
// gpu.draw(..., value, ...) at tests/gpu_formats.c-l:40 (each pixel)
#version 450
struct s_0 {
    vec2 v_uv;
    vec4 v_at;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_v;
} cl_p;
vec4 f_value(s_0 v_q, float v_v) {
    return vec4(v_v, v_v, v_v, 1);
}

layout(location = 0) in vec2 cl_v_uv;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_uv = cl_v_uv;
    cl_c.v_at = gl_FragCoord;
    cl_color = f_value(cl_c, cl_p.v_v);
    if (cl_p.n == 0u) cl_color = vec4(0);
}
// gpu.draw(..., quad, ...) at tests/gpu_formats.c-l:41 (each corner)
#version 450
struct s_0 {
    vec2 v_uv;
    vec4 v_at;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
s_0 f_quad(uint v_i) {
    float v_xs[6] = float[6]((-1), 1, 1, (-1), 1, (-1));
    float v_ys[6] = float[6]((-1), (-1), 1, (-1), 1, 1);
    s_0 v_q = s_0(vec2((((v_xs[v_i] + 1)) / 2), (((1 - v_ys[v_i])) / 2)), vec4(v_xs[v_i], v_ys[v_i], 0, 1));
    return v_q;
}

layout(location = 0) out vec2 cl_v_uv;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = f_quad(cl_i);
    cl_v_uv = cl_c.v_uv;
    gl_Position = cl_c.v_at;
    gl_PointSize = 1.0;
}
// gpu.draw(..., show, ...) at tests/gpu_formats.c-l:41 (each pixel)
#version 450
struct s_0 {
    vec2 v_uv;
    vec4 v_at;
};
layout(binding = 0) uniform sampler2D v_t;
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_k;
} cl_p;
vec4 f_show(s_0 v_q, sampler2D v_t, float v_k) {
    return (texture(v_t, v_q.v_uv) * v_k);
}

layout(location = 0) in vec2 cl_v_uv;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_uv = cl_v_uv;
    cl_c.v_at = gl_FragCoord;
    cl_color = f_show(cl_c, v_t, cl_p.v_k);
    if (cl_p.n == 0u) cl_color = vec4(0);
}
// gpu.draw(..., quad, ...) at tests/gpu_formats.c-l:48 (each corner)
#version 450
struct s_0 {
    vec2 v_uv;
    vec4 v_at;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
s_0 f_quad(uint v_i) {
    float v_xs[6] = float[6]((-1), 1, 1, (-1), 1, (-1));
    float v_ys[6] = float[6]((-1), (-1), 1, (-1), 1, 1);
    s_0 v_q = s_0(vec2((((v_xs[v_i] + 1)) / 2), (((1 - v_ys[v_i])) / 2)), vec4(v_xs[v_i], v_ys[v_i], 0, 1));
    return v_q;
}

layout(location = 0) out vec2 cl_v_uv;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = f_quad(cl_i);
    cl_v_uv = cl_c.v_uv;
    gl_Position = cl_c.v_at;
    gl_PointSize = 1.0;
}
// gpu.draw(..., show, ...) at tests/gpu_formats.c-l:48 (each pixel)
#version 450
struct s_0 {
    vec2 v_uv;
    vec4 v_at;
};
layout(binding = 0) uniform sampler2D v_t;
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_k;
} cl_p;
vec4 f_show(s_0 v_q, sampler2D v_t, float v_k) {
    return (texture(v_t, v_q.v_uv) * v_k);
}

layout(location = 0) in vec2 cl_v_uv;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_uv = cl_v_uv;
    cl_c.v_at = gl_FragCoord;
    cl_color = f_show(cl_c, v_t, cl_p.v_k);
    if (cl_p.n == 0u) cl_color = vec4(0);
}
// gpu.draw(..., quad, ...) at tests/gpu_formats.c-l:56 (each corner)
#version 450
struct s_0 {
    vec2 v_uv;
    vec4 v_at;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
s_0 f_quad(uint v_i) {
    float v_xs[6] = float[6]((-1), 1, 1, (-1), 1, (-1));
    float v_ys[6] = float[6]((-1), (-1), 1, (-1), 1, 1);
    s_0 v_q = s_0(vec2((((v_xs[v_i] + 1)) / 2), (((1 - v_ys[v_i])) / 2)), vec4(v_xs[v_i], v_ys[v_i], 0, 1));
    return v_q;
}

layout(location = 0) out vec2 cl_v_uv;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = f_quad(cl_i);
    cl_v_uv = cl_c.v_uv;
    gl_Position = cl_c.v_at;
    gl_PointSize = 1.0;
}
// gpu.draw(..., show, ...) at tests/gpu_formats.c-l:56 (each pixel)
#version 450
struct s_0 {
    vec2 v_uv;
    vec4 v_at;
};
layout(binding = 0) uniform sampler2D v_t;
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_k;
} cl_p;
vec4 f_show(s_0 v_q, sampler2D v_t, float v_k) {
    return (texture(v_t, v_q.v_uv) * v_k);
}

layout(location = 0) in vec2 cl_v_uv;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_uv = cl_v_uv;
    cl_c.v_at = gl_FragCoord;
    cl_color = f_show(cl_c, v_t, cl_p.v_k);
    if (cl_p.n == 0u) cl_color = vec4(0);
}
// gpu.draw(..., quad, ...) at tests/gpu_formats.c-l:70 (each corner)
#version 450
struct s_0 {
    vec2 v_uv;
    vec4 v_at;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
s_0 f_quad(uint v_i) {
    float v_xs[6] = float[6]((-1), 1, 1, (-1), 1, (-1));
    float v_ys[6] = float[6]((-1), (-1), 1, (-1), 1, 1);
    s_0 v_q = s_0(vec2((((v_xs[v_i] + 1)) / 2), (((1 - v_ys[v_i])) / 2)), vec4(v_xs[v_i], v_ys[v_i], 0, 1));
    return v_q;
}

layout(location = 0) out vec2 cl_v_uv;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = f_quad(cl_i);
    cl_v_uv = cl_c.v_uv;
    gl_Position = cl_c.v_at;
    gl_PointSize = 1.0;
}
// gpu.draw(..., show, ...) at tests/gpu_formats.c-l:70 (each pixel)
#version 450
struct s_0 {
    vec2 v_uv;
    vec4 v_at;
};
layout(binding = 0) uniform sampler2D v_t;
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_k;
} cl_p;
vec4 f_show(s_0 v_q, sampler2D v_t, float v_k) {
    return (texture(v_t, v_q.v_uv) * v_k);
}

layout(location = 0) in vec2 cl_v_uv;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_uv = cl_v_uv;
    cl_c.v_at = gl_FragCoord;
    cl_color = f_show(cl_c, v_t, cl_p.v_k);
    if (cl_p.n == 0u) cl_color = vec4(0);
}
// gpu.draw(..., quad, ...) at tests/gpu_formats.c-l:74 (each corner)
#version 450
struct s_0 {
    vec2 v_uv;
    vec4 v_at;
};
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
s_0 f_quad(uint v_i) {
    float v_xs[6] = float[6]((-1), 1, 1, (-1), 1, (-1));
    float v_ys[6] = float[6]((-1), (-1), 1, (-1), 1, 1);
    s_0 v_q = s_0(vec2((((v_xs[v_i] + 1)) / 2), (((1 - v_ys[v_i])) / 2)), vec4(v_xs[v_i], v_ys[v_i], 0, 1));
    return v_q;
}

layout(location = 0) out vec2 cl_v_uv;
void main() {
    uint cl_i = uint(gl_VertexIndex);
    s_0 cl_c = f_quad(cl_i);
    cl_v_uv = cl_c.v_uv;
    gl_Position = cl_c.v_at;
    gl_PointSize = 1.0;
}
// gpu.draw(..., show, ...) at tests/gpu_formats.c-l:74 (each pixel)
#version 450
struct s_0 {
    vec2 v_uv;
    vec4 v_at;
};
layout(binding = 0) uniform sampler2D v_t;
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_k;
} cl_p;
vec4 f_show(s_0 v_q, sampler2D v_t, float v_k) {
    return (texture(v_t, v_q.v_uv) * v_k);
}

layout(location = 0) in vec2 cl_v_uv;
layout(location = 0) out vec4 cl_color;
void main() {
    uint cl_i = uint(gl_FragCoord.x), cl_y = uint(gl_FragCoord.y);
    s_0 cl_c;
    cl_c.v_uv = cl_v_uv;
    cl_c.v_at = gl_FragCoord;
    cl_color = f_show(cl_c, v_t, cl_p.v_k);
    if (cl_p.n == 0u) cl_color = vec4(0);
}
