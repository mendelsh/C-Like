// gpu.run(..., step, ...) at tests/gpu_struct_slices.c-l:68
#version 450
layout(local_size_x = 64) in;
struct s_0 {
    float v_rate;
    bool v_on;
};
struct s_1 {
    vec3 v_pos;
    float v_mass;
    bool v_alive;
    uint v_hits;
    mat3 v_turn;
    int v_tags[3];
    s_0 v_spin;
    vec3 v_trail[2];
};
layout(std430, binding = 0) buffer B0 { s_1 v_b[]; };
layout(std430, binding = 1) readonly buffer B1 { s_0 v_s[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_dt;
} cl_p;
void f_step(uint v_i, float v_dt) {
    s_1 v_me = v_b[v_i];
    if ((!v_me.v_alive)) {
        return;
    }
    (v_me.v_pos = ((v_me.v_turn * v_me.v_pos) + vec3(v_dt, 0, 0)));
    (v_me.v_hits += uint(v_me.v_tags[(v_i % 3)]));
    (v_me.v_trail[1] = v_me.v_trail[0]);
    (v_me.v_trail[0] = v_me.v_pos);
    (v_b[v_i] = v_me);
    (v_b[v_i].v_mass *= (v_s[(v_i % uint(v_s.length()))].v_on ? v_s[(v_i % uint(v_s.length()))].v_rate : 1));
    (v_b[v_i].v_spin.v_rate += 0.5f);
    (v_b[v_i].v_pos.y -= 1);
    (v_b[v_i].v_tags[2] = int(v_i));
    (v_b[v_i].v_alive = (v_b[v_i].v_mass < 100));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_step(cl_i, cl_p.v_dt);
}
// gpu.run(..., step, ...) at tests/gpu_struct_slices.c-l:74
#version 450
layout(local_size_x = 64) in;
struct s_0 {
    float v_rate;
    bool v_on;
};
struct s_1 {
    vec3 v_pos;
    float v_mass;
    bool v_alive;
    uint v_hits;
    mat3 v_turn;
    int v_tags[3];
    s_0 v_spin;
    vec3 v_trail[2];
};
layout(std430, binding = 0) buffer B0 { s_1 v_b[]; };
layout(std430, binding = 1) readonly buffer B1 { s_0 v_s[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) float v_dt;
} cl_p;
void f_step(uint v_i, float v_dt) {
    s_1 v_me = v_b[v_i];
    if ((!v_me.v_alive)) {
        return;
    }
    (v_me.v_pos = ((v_me.v_turn * v_me.v_pos) + vec3(v_dt, 0, 0)));
    (v_me.v_hits += uint(v_me.v_tags[(v_i % 3)]));
    (v_me.v_trail[1] = v_me.v_trail[0]);
    (v_me.v_trail[0] = v_me.v_pos);
    (v_b[v_i] = v_me);
    (v_b[v_i].v_mass *= (v_s[(v_i % uint(v_s.length()))].v_on ? v_s[(v_i % uint(v_s.length()))].v_rate : 1));
    (v_b[v_i].v_spin.v_rate += 0.5f);
    (v_b[v_i].v_pos.y -= 1);
    (v_b[v_i].v_tags[2] = int(v_i));
    (v_b[v_i].v_alive = (v_b[v_i].v_mass < 100));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_step(cl_i, cl_p.v_dt);
}
