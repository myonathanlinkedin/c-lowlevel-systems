#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#include "core.h"
#include <stdio.h>
#include <assert.h>
#include <stddef.h>

/* Simple macro to report test failures without aborting the whole suite. */
#define TEST_ASSERT(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "Test failure: %s, line %d\n", #expr, __LINE__); \
        ++failures; \
    } else { ++passes; } \
} while (0)

int main(void) {
    size_t failures = 0, passes = 0;

    /* Test 1: Basic initialisation and destruction. */
    GcmaArena arena1;
    TEST_ASSERT(gcma_init(&arena1, 1024, 8) == true);
    TEST_ASSERT(arena1.buffer != NULL);
    TEST_ASSERT(arena1.capacity == 1024);
    TEST_ASSERT(arena1.offset == 0);
    TEST_ASSERT(arena1.alignment == 8);
    gcma_destroy(&arena1);
    TEST_ASSERT(arena1.buffer == NULL);

    /* Test 2: Allocation respects alignment. */
    GcmaArena arena2;
    TEST_ASSERT(gcma_init(&arena2, 256, 16) == true);
    void *p1 = gcma_alloc(&arena2, 30);
    TEST_ASSERT(p1 != NULL);
    TEST_ASSERT(((uintptr_t)p1 & (arena2.alignment - 1)) == 0);
    void *p2 = gcma_alloc(&arena2, 1);
    TEST_ASSERT(p2 != NULL);
    TEST_ASSERT(((uintptr_t)p2 & (arena2.alignment - 1)) == 0);
    /* Ensure that p2 is after p1 with proper padding. */
    TEST_ASSERT((uint8_t *)p2 >= (uint8_t *)p1 + 30);
    gcma_destroy(&arena2);

    /* Test 3: Out‑of‑memory handling. */
    GcmaArena arena3;
    TEST_ASSERT(gcma_init(&arena3, 64, 8) == true);
    void *big = gcma_alloc(&arena3, 64);
    TEST_ASSERT(big != NULL);
    void *too_big = gcma_alloc(&arena3, 1);
    TEST_ASSERT(too_big == NULL);
    gcma_destroy(&arena3);

    /* Test 4: Reset makes memory reusable. */
    GcmaArena arena4;
    TEST_ASSERT(gcma_init(&arena4, 128, 8) == true);
    void *a = gcma_alloc(&arena4, 64);
    TEST_ASSERT(a != NULL);
    gcma_reset(&arena4);
    TEST_ASSERT(arena4.offset == 0);
    void *b = gcma_alloc(&arena4, 128);
    TEST_ASSERT(b != NULL);
    gcma_destroy(&arena4);

    /* Test 5: Invalid parameters are rejected. */
    GcmaArena arena5;
    TEST_ASSERT(gcma_init(&arena5, 0, 8) == false);
    TEST_ASSERT(gcma_init(&arena5, 128, 0) == false);
    TEST_ASSERT(gcma_init(&arena5, 128, 3) == false);   // not power‑of‑two

    /* Summary */
    printf("GCMA tests completed: %zu passed, %zu failed.\n", passes, failures);
    return (failures == 0) ? 0 : 1;
}
