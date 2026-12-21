#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdint.h>

#include "core.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>

/* Helper to duplicate a cache into a new memory block (simulating relocation) */
static KVCache* relocate_cache(const KVCache *src) {
    size_t bytes = sizeof(KVCache) + (size_t)src->capacity * 2U * sizeof(uint32_t);
    KVCache *dst = (KVCache*)malloc(bytes);
    memcpy(dst, src, bytes);
    return dst;
}

/* Unit tests ---------------------------------------------------------- */

static void test_basic_operations(void) {
    uint32_t keys[] = {1, 2, 3};
    uint32_t vals[] = {10, 20, 30};
    KVCache *c = kvcache_create(keys, vals, 3, 8);
    assert(c != NULL);
    uint32_t v;
    assert(kvcache_get(c, 2, &v) && v == 20);
    assert(kvcache_put(c, 4, 40));
    assert(kvcache_get(c, 4, &v) && v == 40);
    assert(kvcache_put(c, 2, 25)); /* overwrite */
    assert(kvcache_get(c, 2, &v) && v == 25);
    kvcache_destroy(c);
}

static void test_deletion_and_reuse(void) {
    KVCache *c = kvcache_create(NULL, NULL, 0, 4);
    assert(kvcache_put(c, 5, 50));
    assert(kvcache_put(c, 9, 90));
    uint32_t v;
    assert(kvcache_get(c, 5, &v) && v == 50);
    assert(kvcache_delete(c, 5));
    assert(!kvcache_get(c, 5, &v));
    /* Reuse slot */
    assert(kvcache_put(c, 13, 130));
    assert(kvcache_get(c, 13, &v) && v == 130);
    kvcache_destroy(c);
}

static void test_position_independence(void) {
    uint32_t keys[] = {7, 14, 21};
    uint32_t vals[] = {70, 140, 210};
    KVCache *c1 = kvcache_create(keys, vals, 3, 8);
    assert(c1 != NULL);
    KVCache *c2 = relocate_cache(c1);
    uint32_t v;
    assert(kvcache_get(c2, 14, &v) && v == 140);
    assert(kvcache_put(c2, 28, 280));
    assert(kvcache_get(c2, 28, &v) && v == 280);
    kvcache_destroy(c1);
    kvcache_destroy(c2);
}

int main(void) {
    test_basic_operations();
    test_deletion_and_reuse();
    test_position_independence();
    printf("All KVCache tests passed.\n");
    return 0;
}
