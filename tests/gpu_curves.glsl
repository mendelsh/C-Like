// gpu.run(..., curves, ...) at tests/gpu_curves.c-l:30
#version 450
layout(local_size_x = 64) in;
layout(std430, binding = 0) readonly buffer B0 { float v_x[]; };
layout(std430, binding = 1) buffer B1 { float v_out[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
} cl_p;
void f_curves(uint v_i) {
    float v_v = v_x[v_i];
    float v_p = (abs(v_v) + 0.5f);
    (v_out[((14 * v_i) + 0)] = sin(v_v));
    (v_out[((14 * v_i) + 1)] = cos(v_v));
    (v_out[((14 * v_i) + 2)] = tan((v_v * 0.3f)));
    (v_out[((14 * v_i) + 3)] = asin((v_v / 4)));
    (v_out[((14 * v_i) + 4)] = acos((v_v / 4)));
    (v_out[((14 * v_i) + 5)] = atan(v_v));
    (v_out[((14 * v_i) + 6)] = atan((v_v), ((1.5f - v_v))));
    (v_out[((14 * v_i) + 7)] = sinh((v_v / 2)));
    (v_out[((14 * v_i) + 8)] = cosh((v_v / 2)));
    (v_out[((14 * v_i) + 9)] = tanh(v_v));
    (v_out[((14 * v_i) + 10)] = exp((v_v / 2)));
    (v_out[((14 * v_i) + 11)] = exp2(v_v));
    (v_out[((14 * v_i) + 12)] = log(v_p));
    (v_out[((14 * v_i) + 13)] = log2(v_p));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_curves(cl_i);
}
