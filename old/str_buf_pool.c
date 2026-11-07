#include "str_buf_pool.h"

#include <stdlib.h>


void str_buf_pool_init(str_buf_pool_t *pool, char *buf, unsigned buf_size) {
    pool->cap = buf_size;
    pool->used = 0;
    pool->buf = buf;
}

str_buf_pool_t str_buf_pool_make(unsigned buf_size) {
    str_buf_pool_t pool;
    pool.buf = malloc(buf_size);
    pool.cap = pool.buf ? buf_size : 0;
    pool.used = 0;
    return pool;
}

void str_buf_pool_free(str_buf_pool_t *pool) {
    if (!pool) return;
    if (pool->buf) free(pool->buf);
    pool->buf = NULL;
    pool->cap = 0;
    pool->used = 0;
}

char *str_buf_pool_alloc(str_buf_pool_t *pool, unsigned str_len) {
    if (str_len > pool->cap - pool->used) return NULL;
    char *ptr = pool->buf + pool->used;
    pool->used += str_len;
    return ptr;
}

void str_buf_pool_clear(str_buf_pool_t *pool) {
    pool->used = 0;
}
