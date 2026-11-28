#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#include "core.h"
#include "types.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>

#define POOL_SIZE (1024 * 1024) // 1 MiB

static unsigned char global_pool[POOL_SIZE];

static void test_initialisation(void) {
    assert(allocator_init(global_pool, POOL_SIZE) == true);
    /* Re‑initialisation must fail. */
    assert(allocator_init(global_pool, POOL_SIZE) == false);
    assert(allocator_remaining() == POOL_SIZE);
}

static void test_basic_allocation(void) {
    size_t align = 16;
    size_t req = 64;
    void *p = allocator_alloc(req, align);
    assert(p != NULL);
    assert(((uintptr_t)p & (align - 1)) == 0);
    /* Write and read back to ensure the memory is usable. */
    memset(p, 0xAA, req);
    for (size_t i = 0; i < req; ++i) {
        assert(((unsigned char *)p)[i] == 0xAA);
    }
    size_t remaining = allocator_remaining();
    assert(remaining <= POOL_SIZE - align_up(req, align));
    (void)remaining; // silence unused warning in release builds
}

static void test_multiple_allocations(void) {
    const size_t n = 100;
    void *ptrs[n];
    size_t align = 32;
    size_t size = 128;

    for (size_t i = 0; i < n; ++i) {
        ptrs[i] = allocator_alloc(size, align);
        assert(ptrs[i] != NULL);
        assert(((uintptr_t)ptrs[i] & (align - 1)) == 0);
        /* Ensure blocks do not overlap. */
        for (size_t j = 0; j < i; ++j) {
            assert(ptrs[i] != ptrs[j]);
        }
    }

    size_t used = POOL_SIZE - allocator_remaining();
    assert(used >= n * align_up(size, align));
}

static void test_out_of_memory(void) {
    /* Exhaust the pool deliberately. */
    size_t huge = POOL_SIZE;
    void *p = allocator_alloc(huge, 8);
    assert(p == NULL); // cannot allocate whole pool after previous allocations

    /* Reset and allocate the whole pool in one go. */
    allocator_reset();
    p = allocator_alloc(POOL_SIZE, 8);
    assert(p != NULL);
    assert(allocator_remaining() == 0);
    /* Any further allocation must fail. */
    assert(allocator_alloc(1, 1) == NULL);
}

static void test_reset(void) {
    allocator_reset();
    assert(allocator_remaining() == POOL_SIZE);
    void *p = allocator_alloc(256, 64);
    assert(p != NULL);
    allocator_reset();
    assert(allocator_remaining() == POOL_SIZE);
    /* After reset the same address should be returned (bump allocator). */
    void *q = allocator_alloc(256, 64);
    assert(q == p);
}

int main(void) {
    test_initialisation();
    test_basic_allocation();
    test_multiple_allocations();
    test_out_of_memory();
    test_reset();

    printf("All allocator unit tests passed.\n");
    return 0;
}
