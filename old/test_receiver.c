#include "str_pool.h"
#include "receiver.h"
#include <stdio.h>

int main() {
    str_pool_t *pool = str_pool_make(1024);

    cl_receiver_variant_t variants[] = {
        { .ptr_count = 1, .type_name = "bitset_t", .c_interop_func_name = "cl_bitset_t_reciver_set" },
        { .ptr_count = 0, .type_name = "fraction_t", .c_interop_func_name = "cl_fraction_t_reciver_set" },
        { .ptr_count = 3, .type_name = "some_type", .c_interop_func_name = "cl_some_type_reciver_set" },
    };

    cl_receiver_group_t group = {
        .variant_count = sizeof(variants) / sizeof(variants[0]),
        .variants = variants,
        .receiver_name = "set",
    };

    cl_receiver_emit_generic(&group);

    printf("\n");

    char *input =   "void .set(bitset_t *bs; int pos) {\n"
                    "    bs |= (bitset_t)1 << pos;\n"
                    "}\n";
    cl_receiver_variant_t variant = cl_parse_receiver_variant(input, pool);

    printf("%s\n", variant.type_name);
    printf("%d\n", variant.ptr_count);
    printf("%s\n", variant.c_interop_func_name);

    str_pool_free(pool);

    return 0;
}
