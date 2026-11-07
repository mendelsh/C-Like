#pragma once

//
// str_bop_pool.h (str buffer optional promotion pool)
//

#include "str_buf_pool.h"

typedef struct str_bop_pool_t str_bop_pool_t;

struct str_bop_pool_t {
    struct next_mem_s {
        struct next_mem_s *next;
        char mem[];
    } *optional_next;

    str_buf_pool_t pool;
};

// if str_bop_pool_init is used, then,
// str_bop_pool_t will not own the buffer.
// the capacity of the buffer is set to buf_size.
//
// if you want the pool to own the buffer, use str_bop_pool_make
void str_bop_pool_init(str_bop_pool_t *pool, char *buf, unsigned buf_size);

// CALL ONLY if you created the pool with str_bop_pool_init
void str_bop_pool_uninit(str_bop_pool_t *pool);

// str_len is the count of bytes to allocate.
// the user decides if the string is null terminated or not.
char *str_bop_pool_alloc(str_bop_pool_t *pool, unsigned str_len);

// set the used count to zero.
// if the optional_next is not NULL, it will be freed
void str_bop_pool_clear(str_bop_pool_t *pool);

// see str_bop_pool_init doc comment for details.
//
// in case of memory allocation failure,
// the pool.pool.buf will be set to NULL and pool.pool.cap will be set to 0
str_bop_pool_t str_bop_pool_make(unsigned buf_size);

// CALL ONLY if you created the pool with str_bop_pool_make
void str_bop_pool_free(str_bop_pool_t *pool);


