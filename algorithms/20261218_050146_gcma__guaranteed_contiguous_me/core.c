#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#include "core.h"
#include <stdlib.h>
#include <string.h>
#include <assert.h>

/* Helper: round up a value to the next multiple of align (align must be power of two). */
static inline size_t align_up(size_t value, size_t align) {
    assert((align & (align - 1)) == 0);               // power‑of‑two check
    return (value + (align - 1)) & ~(align - 1);
}

bool gcma_init(GcmaArena *arena, size_t capacity, size_t alignment) {
    if (!arena || capacity == 0 || alignment == 0) {
        return false;
    }
    /* Alignment must be a power of two. */
    if ((alignment & (alignment - 1)) != 0) {
        return false;
    }
    arena->buffer = (uint8_t *)malloc(capacity);
    if (!arena->buffer) {
        return false;
    }
    arena->capacity  = capacity;
    arena->offset    = 0;
    arena->alignment = alignment;
    /* Zero the buffer for deterministic behaviour in tests. */
    memset(arena->buffer, 0, capacity);
    return true;
}

void gcma_destroy(GcmaArena *arena) {
    if (arena && arena->buffer) {
        free(arena->buffer);
        arena->buffer = NULL;
        arena->capacity = 0;
        arena->offset = 0;
        arena->alignment = 0;
    }
}

void *gcma_alloc(GcmaArena *arena, size_t size) {
    if (!arena || !arena->buffer || size == 0) {
        return NULL;
    }
    size_t aligned_offset = align_up(arena->offset, arena->alignment);
    size_t new_offset = aligned_offset + size;
    if (new_offset > arena->capacity) {
        return NULL;    // out of memory
    }
    void *ptr = arena->buffer + aligned_offset;
    arena->offset = new_offset;
    return ptr;
}

void gcma_reset(GcmaArena *arena) {
    if (arena) {
        arena->offset = 0;
    }
}
