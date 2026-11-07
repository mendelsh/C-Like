#include "str_pool.h"
#include <stdlib.h>
#include <stdbool.h>


struct block {
    unsigned cap, used;
    struct block *prev;
    char data[];
};

static struct block *block_new(unsigned cap) {
    struct block *b = malloc(sizeof(*b) + cap * sizeof(char));
    if (!b) return NULL;
    b->prev = NULL;
    b->cap = cap;
    b->used = 0;
    return b;
}

typedef struct {
    unsigned cap, len;
    char **ptrs;
} list;

static void list_init(list *l, unsigned cap) {
    l->cap = 0; // in case malloc fails cap will be 0
    l->len = 0;
    l->ptrs = malloc(cap * sizeof(l->ptrs[0]));
    if (!l->ptrs) return;
    l->cap = cap;
}

static bool list_push(list *l, char *ptr) {
    const unsigned cap = l->cap;

    if (l->len == cap) {
        l->cap = cap ? cap << 1 : 8;
        char **tmp = realloc(l->ptrs, l->cap * sizeof(l->ptrs[0]));
        if (!tmp) return false;
        l->ptrs = tmp;
    }
    l->ptrs[l->len++] = ptr;
    return true;
}

static void list_free(list *l) {
    for (unsigned i = 0; i < l->len; i++) free(l->ptrs[i]);
    free(l->ptrs);
}

struct str_pool_t {
    struct block *head;
    list large_strings;
};

static bool pool_init(str_pool_t *pool, unsigned initial_capacity) {
    pool->head = block_new(initial_capacity);
    if (!pool->head) return false;
    list_init(&pool->large_strings, initial_capacity);
    if (!pool->large_strings.ptrs) {
        free(pool->head);
        return false;
    }
    return true;
}

str_pool_t *str_pool_make(unsigned initial_capacity) {
    str_pool_t *pool = malloc(sizeof(*pool));
    if (!pool) return NULL;
    if (!pool_init(pool, initial_capacity)) {
        free(pool);
        return NULL;
    }
    return pool;
}

void str_pool_free(str_pool_t *pool) {
    if (!pool) return;
    struct block *b = pool->head;
    while (b) {
        struct block *bp = b->prev;
        free(b);
        b = bp;
    }
    list_free(&pool->large_strings);
    free(pool);
}

char *str_pool_alloc(str_pool_t *pool, unsigned len) {
    const unsigned cap = pool->head->cap;

    // if it's not a large string (large string: len more than half of capacity)
    if (len < cap >> 1) {
        // is there enough space in the current block?
        if (pool->head->used + len <= cap) {
            char *ptr = pool->head->data + pool->head->used;
            pool->head->used += len;
            return ptr;
        }
        // no, allocate a new block
        struct block *b = block_new(cap);
        if (!b) return NULL;
        b->prev = pool->head;
        pool->head = b;
        char *ptr = b->data;
        b->used = len;
        return ptr;
    }
    // it's a large string
    char *ptr = malloc(len);
    if (!ptr) return NULL;
    if (!list_push(&pool->large_strings, ptr)) {
        free(ptr);
        return NULL;
    }
    return ptr;
}
