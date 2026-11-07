#pragma once

typedef struct str_pool_t str_pool_t;

str_pool_t *str_pool_make(unsigned initial_capacity);
void str_pool_free(str_pool_t *pool);
char *str_pool_alloc(str_pool_t *pool, unsigned len);


