#include "receiver.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/*
   example:

    void .set(bitset_t *bs; int pos);
    bool .set(fraction_t f; int num; int den);
    int *.set(some_type ***t; ...);

    #define CL_RECEIVER_SET(r, ...) _Generic((r), \
        bitset_t: cl_bitset_t_receiver_set(&(r), __VA_ARGS__), \
        bitset_t *: cl_bitset_t_receiver_set((r), __VA_ARGS__), \
        fraction_t: cl_fraction_t_receiver_set(&(r), __VA_ARGS__), \
        some_type: cl_some_type_receiver_set(&&&(r), __VA_ARGS__), \
        some_type *: cl_some_type_receiver_set(&&(r), __VA_ARGS__), \
        some_type **: cl_some_type_receiver_set(&(r), __VA_ARGS__), \
        some_type ***: cl_some_type_receiver_set((r), __VA_ARGS__), \
    )

*/

void cl_receiver_emit_generic(cl_receiver_group_t *group) {
    printf("#define CL_RECEIVER_%s(r, ...) _Generic((r), \\\n", group->receiver_name);

    for (unsigned i = 0; i < group->variant_count; i++) {
        cl_receiver_variant_t variant = group->variants[i];

        for (unsigned j = 0; j <= variant.ptr_count; j++) {
            int is_last = (i == group->variant_count - 1) && (j == variant.ptr_count);

            printf("    %s ", variant.type_name);

            for (unsigned p = 0; p < j; p++) printf("*");

            printf(": %s(", variant.c_interop_func_name);

            for (unsigned r = 0; r < (variant.ptr_count - j); r++) printf("&");

            printf("(r), __VA_ARGS__)%s \\\n", is_last ? "" : ",");
        }
    }

    printf(")\n");
}

cl_receiver_variant_t cl_parse_receiver_variant(const char *input, str_pool_t *pool) {
    cl_receiver_variant_t variant = {0};

    // Extract method_name (from '.' up to '(' or space)
    const char *dot = strchr(input, '.');
    if (!dot) return variant;
    dot++; // skip '.'
    
    const char *method_end = strpbrk(dot, " (");
    if (!method_end) return variant;
    
    char *method_name = strndup(dot, method_end - dot);

    // Locate receiver argument inside '(' up to ';' or ')'
    const char *open_paren = strchr(method_end, '(');
    if (!open_paren) {
        free(method_name);
        return variant;
    }
    open_paren++; // skip '('

    const char *recv_end = strpbrk(open_paren, ";)");
    if (!recv_end) {
        free(method_name);
        return variant;
    }

    // Count '*' in receiver section
    for (const char *p = open_paren; p < recv_end; p++) {
        if (*p == '*') {
            variant.ptr_count++;
        }
    }

    // Extract base type_name (skip leading space, read identifier)
    while (open_paren < recv_end && (*open_paren == ' ' || *open_paren == '\t')) {
        open_paren++;
    }

    const char *type_end = open_paren;
    while (type_end < recv_end && *type_end != ' ' && *type_end != '\t' && *type_end != '*') {
        type_end++;
    }

    if (type_end > open_paren) {
        unsigned ident_len = type_end - open_paren;
        variant.type_name = str_pool_alloc(pool, ident_len + 1);
        if (variant.type_name) {
            memcpy(variant.type_name, open_paren, ident_len);
            variant.type_name[ident_len] = '\0';
        }
    }

    // Construct full function name
    if (variant.type_name && method_name) {
        size_t len = snprintf(NULL, 0, "cl_%s_receiver_%s", variant.type_name, method_name) + 1;
        variant.c_interop_func_name = str_pool_alloc(pool, len);
        if (variant.c_interop_func_name) {
            snprintf(variant.c_interop_func_name, len, "cl_%s_receiver_%s", variant.type_name, method_name);
        }
    }

    free(method_name);
    return variant;
}
