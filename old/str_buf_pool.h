#pragma once

typedef struct str_buf_pool_t str_buf_pool_t;

struct str_buf_pool_t {
    unsigned used, cap;
    char *buf;
};

// if str_buf_pool_init is used, then,
// str_buf_pool_t will not own the buffer.
// the cupacity of the buffer is set to buf_size.
//
// if you want the pool to own the buffer, use str_buf_pool_make
void str_buf_pool_init(str_buf_pool_t *pool, char *buf, unsigned buf_size);

// str_len is the count of bytes to allocate.
// the user decides if the string is null terminated or not.
char *str_buf_pool_alloc(str_buf_pool_t *pool, unsigned str_len);

// just set the used count to zero
void str_buf_pool_clear(str_buf_pool_t *pool);

// see str_buf_pool_init doc comment for details.
//
// in case of memory allocation failure,
// the pool.buf will be set to NULL and pool.cap will be set to 0
str_buf_pool_t str_buf_pool_make(unsigned buf_size);

// CALL ONLY if you created the pool with str_buf_pool_make
void str_buf_pool_free(str_buf_pool_t *pool);
