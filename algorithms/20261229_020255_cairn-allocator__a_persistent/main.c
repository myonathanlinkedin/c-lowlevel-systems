#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include "types.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>

int main(void) {
    const char *path = "cairn_mem.bin";
    const size_t capacity = 1024 * 1024;   // 1 MiB persistent region

    /* Ensure a clean start. */
    remove(path);

    CairnAllocator alloc = {0};
    assert(cairn_init(&alloc, path, capacity));

    /* 1. Zero‑size allocation must return NULL. */
    assert(cairn_alloc(&alloc, 0) == NULL);

    /* 2. Normal allocations. */
    void *p1 = cairn_alloc(&alloc, 100);
    assert(p1 != NULL);
    memset(p1, 0xAA, 100);

    void *p2 = cairn_alloc(&alloc, 200);
    assert(p2 != NULL);
    memset(p2, 0xBB, 200);

    /* Verify ordering and alignment. */
    assert((uintptr_t)p2 > (uintptr_t)p1);
    assert(((uintptr_t)p2 - (uintptr_t)p1) >= 104);   // 100 rounded up to 8‑byte boundary

    /* 3. Allocation that would overflow must fail. */
    void *p_big = cairn_alloc(&alloc, capacity);     // too large
    assert(p_big == NULL);

    /* 4. Reset behaviour. */
    cairn_reset(&alloc);
    void *p3 = cairn_alloc(&alloc, 50);
    assert(p3 != NULL);
    assert(p3 == alloc.buffer);                      // should start at buffer base

    /* 5. Persistence – sync, destroy, re‑initialise. */
    assert(cairn_sync(&alloc));
    cairn_destroy(&alloc);

    CairnAllocator alloc2 = {0};
    assert(cairn_init(&alloc2, path, capacity));

    /* After re‑initialisation the allocator starts empty (offset == 0). */
    assert(alloc2.offset == 0);

    /* The first 50 bytes we wrote after reset were zero‑initialised. */
    void *p4 = cairn_alloc(&alloc2, 50);
    assert(p4 != NULL);
    for (size_t i = 0; i < 50; ++i) {
        assert(((uint8_t *)p4)[i] == 0);
    }

    /* 6. Alignment guarantee – any allocation must be 8‑byte aligned. */
    void *p5 = cairn_alloc(&alloc2, 1);
    assert(p5 != NULL);
    assert(((uintptr_t)p5 & (uintptr_t)7) == 0);   // low 3 bits zero

    /* Clean up. */
    cairn_destroy(&alloc2);
    remove(path);

    printf("All Cairn‑Allocator tests passed.\n");
    return 0;
}
