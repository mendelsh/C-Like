// gpu.run(..., k, ...) at tests/gpu_narrow.c-l:49
#version 450
layout(local_size_x = 64) in;
struct s_0 {
    int v_r;
    int v_g;
    int v_depth;
    int v_tag;
};
layout(std430, binding = 0) buffer B0 { uint v_img[]; };
layout(std430, binding = 1) buffer B1 { uint v_h[]; };
layout(std430, binding = 2) readonly buffer B2 { uint v_name[]; };
layout(std430, binding = 3) buffer B3 { s_0 v_px[]; };
layout(push_constant) uniform P {
    layout(offset = 0) uint n;
    layout(offset = 4) uint cl_len_img;
    layout(offset = 8) uint cl_len_h;
    layout(offset = 12) uint cl_len_name;
    layout(offset = 16) int v_step;
    layout(offset = 20) int cl_pv_base_0;
    layout(offset = 24) int cl_pv_base_1;
    layout(offset = 28) int cl_pv_base_2;
    layout(offset = 32) int cl_pv_base_3;
} cl_p;
int cl_w8(int x) { return (x << 24) >> 24; }
int cl_wu8(int x) { return x & 0xff; }
int cl_w16(int x) { return (x << 16) >> 16; }
int cl_wu16(int x) { return x & 0xffff; }
int cl_post_w8(inout int x, int d) { int o = x; x = cl_w8(x + d); return o; }
int cl_post_wu8(inout int x, int d) { int o = x; x = cl_wu8(x + d); return o; }
int cl_post_w16(inout int x, int d) { int o = x; x = cl_w16(x + d); return o; }
int cl_post_wu16(inout int x, int d) { int o = x; x = cl_wu16(x + d); return o; }
int cl_get_v_img(uint i) { uint v = (v_img[i >> 2u] >> ((i & 3u) * 8u)) & 0xffu; return int(v); }
int cl_set_v_img(uint i, int x) { uint w = i >> 2u, sh = (i & 3u) * 8u; atomicAnd(v_img[w], ~(0xffu << sh)); atomicOr(v_img[w], (uint(x) & 0xffu) << sh); return cl_wu8(x); }
int cl_post_v_img(uint i, int d) { int o = cl_get_v_img(i); cl_set_v_img(i, o + d); return o; }
int cl_get_v_h(uint i) { uint v = (v_h[i >> 1u] >> ((i & 1u) * 16u)) & 0xffffu; return int(v << 16u) >> 16; }
int cl_set_v_h(uint i, int x) { uint w = i >> 1u, sh = (i & 1u) * 16u; atomicAnd(v_h[w], ~(0xffffu << sh)); atomicOr(v_h[w], (uint(x) & 0xffffu) << sh); return cl_w16(x); }
int cl_post_v_h(uint i, int d) { int o = cl_get_v_h(i); cl_set_v_h(i, o + d); return o; }
int cl_get_v_name(uint i) { uint v = (v_name[i >> 2u] >> ((i & 3u) * 8u)) & 0xffu; return int(v << 24u) >> 24; }
int f_brighten(int v_v, int v_by) {
    return cl_wu8(int(cl_wu8(int(((v_v + v_by))))));
}

void f_k(uint v_i, int v_step, s_0 v_base) {
    int v_c = cl_w8(int(cl_w8(int(((cl_get_v_name(uint((v_i % cl_p.cl_len_name))) + v_step))))));
    int v_u = cl_wu8(int(250));
    (v_u = cl_wu8(int(v_u + (cl_wu8(int(v_i)) * 3))));
    int v_s = cl_w16(int(cl_w16(int(((30000 + (int(v_i) * 1000)))))));
    cl_set_v_img(uint(v_i), cl_wu8(int(f_brighten(cl_wu8(int(cl_get_v_img(uint(v_i)))), 100))));
    cl_post_v_img(uint(v_i), 1);
    cl_set_v_h(uint(v_i), cl_get_v_h(uint(v_i)) - int(cl_w16(int(((v_s / 2))))));
    cl_set_v_h(uint(v_i), cl_w16(int((cl_get_v_h(uint(v_i)) * 2))));
    int v_before = cl_w8(int(cl_post_w8(v_c, 1)));
    (v_px[v_i].v_r = cl_wu8(int(cl_wu8(int(((v_px[v_i].v_r + v_base.v_r)))))));
    (v_px[v_i].v_depth = cl_w16(int(cl_w16(int(((v_px[v_i].v_depth - v_base.v_depth)))))));
    (v_px[v_i].v_tag = cl_w8(int(((v_c == 66) ? 89 : v_before))));
    (v_px[v_i].v_g = cl_wu8(int(cl_wu8(int((((v_u + cl_p.cl_len_img) + cl_p.cl_len_h)))))));
}

void main() {
    uint cl_i = gl_GlobalInvocationID.x;
    if (cl_i >= cl_p.n) return;
    f_k(cl_i, cl_p.v_step, s_0(cl_p.cl_pv_base_0, cl_p.cl_pv_base_1, cl_p.cl_pv_base_2, cl_p.cl_pv_base_3));
}
