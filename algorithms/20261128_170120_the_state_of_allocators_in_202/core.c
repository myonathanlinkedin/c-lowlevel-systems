#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#include "core.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>

static Allocator g_alloc = {0};

static inline bool is_power_of_two(size_t x) {
    return x != 0 && (x & (x - 1)) == 0;
}

/* Align a value up to the next multiple of align (align must be power‑of‑two). */
static inline size_t align_up(size_t value, size_t align) {
    assert(is_power_of_two(align));
    return (value + (align - 1)) & ~(align - 1);
}

bool allocator_init(void *buffer, size_t size) {
    if (g_alloc.initialized) return false;
    if (buffer == NULL || size == 0) return false;

    g_alloc.base = (unsigned char *)buffer;
    g_alloc.capacity = size;
    atomic_store(&g_alloc.offset, 0);
    g_alloc.initialized = true;
    return true;
}

void *allocator_alloc(size_t size, size_t align) {
    if (!g_alloc.initialized) return NULL;
    if (size == 0) size = 1;               // guarantee non‑zero allocation
    if (!is_power_of_two(align)) return NULL;

    size_t current, aligned, new_offset;
    do {
        current = atomic_load(&g_alloc.offset);
        aligned = align_up(current, align);
        new_offset = aligned + size;
        if (new_offset > g_alloc.capacity) {
            return NULL; // out of memory
        }
        /* Attempt to claim the region atomically. */
    } while (!atomic_compare_exchange_weak(&g_alloc.offset, &current, new_offset));

    return (void *)(g_alloc.base + aligned);
}

void allocator_reset(void) {
    if (!g_alloc.initialized) return;
    atomic_store(&g_alloc.offset, 0);
}

size_t allocator_remaining(void) {
    if (!g_alloc.initialized) return 0;
    size_t used = atomic_load(&g_alloc.offset);
    return (used <= g_alloc.capacity) ? (g_alloc.capacity - used) : 0;
}
