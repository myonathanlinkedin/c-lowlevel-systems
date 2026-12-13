#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdint.h>

#include "types.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>

int main(void) {
    Allocator alloc;
    const size_t POOL_SIZE = 1024 * 64; /* 64 KiB pool for tests. */
    assert(allocator_init(&alloc, POOL_SIZE));

    /* Test 1: simple allocation and retrieval. */
    size_t h1 = allocator_alloc(&alloc, 32);
    assert(h1 != 0);
    uint8_t *p1 = (uint8_t *)allocator_get_ptr(&alloc, h1);
    assert(p1 != NULL);
    memset(p1, 0xAA, 32);
    for (size_t i = 0; i < 32; ++i) {
        assert(p1[i] == 0xAA);
    }

    /* Test 2: allocate several blocks, free some, then compact. */
    size_t handles[10];
    for (int i = 0; i < 10; ++i) {
        handles[i] = allocator_alloc(&alloc, 64 + i * 8);
        assert(handles[i] != 0);
        uint8_t *ptr = (uint8_t *)allocator_get_ptr(&alloc, handles[i]);
        assert(ptr != NULL);
        memset(ptr, (uint8_t)i, 64 + i * 8);
    }

    /* Free even-indexed handles. */
    for (int i = 0; i < 10; i += 2) {
        allocator_free(&alloc, handles[i]);
    }

    /* Capture data of odd-indexed handles before compaction. */
    uint8_t pre_compact_data[10][128];
    for (int i = 1; i < 10; i += 2) {
        uint8_t *ptr = (uint8_t *)allocator_get_ptr(&alloc, handles[i]);
        assert(ptr != NULL);
        size_t sz = 64 + i * 8;
        memcpy(pre_compact_data[i], ptr, sz);
    }

    /* Perform compaction. */
    allocator_compact(&alloc);

    /* Verify that odd-indexed handles still point to valid data and that data is unchanged. */
    for (int i = 1; i < 10; i += 2) {
        uint8_t *ptr = (uint8_t *)allocator_get_ptr(&alloc, handles[i]);
        assert(ptr != NULL);
        size_t sz = 64 + i * 8;
        assert(memcmp(ptr, pre_compact_data[i], sz) == 0);
    }

    /* Verify that freed handles are now invalid. */
    for (int i = 0; i < 10; i += 2) {
        assert(allocator_get_ptr(&alloc, handles[i]) == NULL);
    }

    /* Test 3: allocate after compaction to ensure pool space is reclaimed. */
    size_t h_big = allocator_alloc(&alloc, POOL_SIZE / 2);
    assert(h_big != 0);
    uint8_t *p_big = (uint8_t *)allocator_get_ptr(&alloc, h_big);
    assert(p_big != NULL);
    memset(p_big, 0x55, POOL_SIZE / 2);
    for (size_t i = 0; i < POOL_SIZE / 2; ++i) {
        assert(p_big[i] == 0x55);
    }

    allocator_destroy(&alloc);
    printf("All tests passed.\n");
    return 0;
}
