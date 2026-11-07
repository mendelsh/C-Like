#pragma  once

#include "str_pool.h"

typedef struct {
    unsigned ptr_count;
    char *type_name;
    char *c_interop_func_name;
} cl_receiver_variant_t;

typedef struct {
    unsigned variant_count;
    cl_receiver_variant_t *variants;
    char *receiver_name;
} cl_receiver_group_t;

void cl_receiver_emit_generic(cl_receiver_group_t *group);

cl_receiver_variant_t cl_parse_receiver_variant(const char *input, str_pool_t *pool);
