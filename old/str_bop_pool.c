#include "str_bop_pool.h"
#include <stdlib.h>
#include <stdbool.h>

static bool create_next_mem(str_bop_pool_t *pool, unsigned next_size) {
    struct next_mem_s *node = malloc(sizeof(*node) + next_size);
    if (!node) return false;
    node->next = pool->optional_next;
    pool->optional_next = node;
    return true;
}

static void free_next_mem(str_bop_pool_t *pool) {
    struct next_mem_s *current = pool->optional_next;
    while (current) {
        struct next_mem_s *next = current->next;
        free(current);
        current = next;
    }
    pool->optional_next = NULL;
}

void str_bop_pool_init(str_bop_pool_t *pool, char *buf, unsigned buf_size) {
    if (!pool) return;
    str_buf_pool_init(&pool->pool, buf, buf_size);
    pool->optional_next = NULL;
}

void str_bop_pool_uninit(str_bop_pool_t *pool) {
    if (!pool) return;
    free_next_mem(pool);
    pool->pool.buf = NULL;
    pool->pool.cap = 0;
    pool->pool.used = 0;
}

char *str_bop_pool_alloc(str_bop_pool_t *pool, unsigned str_len) {
    if (!pool) return NULL;
    char *ptr = str_buf_pool_alloc(&pool->pool, str_len);
    if (!ptr) {
        if (!create_next_mem(pool, str_len)) return NULL;
        ptr = pool->optional_next->mem;
    }
    return ptr;
}

void str_bop_pool_clear(str_bop_pool_t *pool) {
    if (!pool) return;
    str_buf_pool_clear(&pool->pool);
    free_next_mem(pool);
}

str_bop_pool_t str_bop_pool_make(unsigned buf_size) {
    str_bop_pool_t pool;
    pool.pool = str_buf_pool_make(buf_size);
    pool.optional_next = NULL;
    return pool;
}

void str_bop_pool_free(str_bop_pool_t *pool) {
    if (!pool) return;
    str_buf_pool_free(&pool->pool);
    free_next_mem(pool);
}

