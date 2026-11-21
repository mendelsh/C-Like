/* Plain C using c-like modules, through the .h files clc makes. */
#include <stdio.h>

#include "counter.h"
#include "geo.h"
#include "text.h"

int main(void) {
    cl_module_counter_t c = {0};
    cl_module_counter_add(&c, 2);
    cl_module_counter_add(&c, 3);
    printf("%d %d\n", c.n, cl_module_counter_total);
    printf("%u %g\n", cl_module_counter_spin(0x10000001u), cl_module_counter_cube(1.5));
    struct cl_module_counter_stats st = cl_module_counter_stats_now;
    printf("%d\n", st.adds);
    printf("%d %d\n", cl_module_counter_value(&c), cl_module_counter_scaled(7));

    cl_module_geo_point a = cl_module_geo_at(0, 0);
    struct cl_module_geo_point b = cl_module_geo_at(3, 4);
    printf("%g\n", cl_module_geo_dist2(a, b));

    cl_module_base_pair__int s = cl_module_counter_span(&c);
    cl_module_base_pair__int x = cl_module_geo_box(b);
    printf("%d %d %d\n", s.b, x.b, cl_module_base_calls);

    slice__const_char words = { "hello world", 11 };
    slice__const_char w = cl_module_text_first_word(words);
    printf("%zu %.*s\n", cl_module_text_count(words, 'o'), (int)w.len, w.ptr);
    printf("%zu %s\n", cl_module_text_sample.len, cl_module_text_sample_c);
    return 0;
}
