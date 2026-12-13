#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#include "types.h"
#include <stdlib.h>
#include <string.h>
#include <assert.h>

/* Helper: find a free handle slot. Returns 0 if none available (handle 0 is reserved). */
static size_t find_free_handle(Allocator *a) {
    for (size_t i = 1; i < MAX_HANDLES; ++i) {
        if (!a->handle_used[i]) {
            return i;
        }
    }
    return 0;
}

/* Initialise the allocator. */
bool allocator_init(Allocator *a, size_t capacity) {
    if (!a || capacity == 0) {
        return false;
    }
    a->memory = (uint8_t *)malloc(capacity);
    if (!a->memory) {
        return false;
    }
    a->capacity = capacity;
    a->used = 0;
    memset(a->handle_table, 0, sizeof(a->handle_table));
    memset(a->handle_used, 0, sizeof(a->handle_used));
    return true;
}

/* Destroy the allocator and free its resources. */
void allocator_destroy(Allocator *a) {
    if (a && a->memory) {
        free(a->memory);
        a->memory = NULL;
        a->capacity = 0;
        a->used = 0;
    }
}

/* Allocate a block. */
size_t allocator_alloc(Allocator *a, size_t size) {
    if (!a || size == 0) {
        return 0;
    }

    /* Find a free handle first to guarantee we can record the allocation. */
    size_t handle = find_free_handle(a);
    if (handle == 0) {
        return 0; /* No handles left. */
    }

    /* Compute required space: header + payload, with alignment to sizeof(void*). */
    size_t total = sizeof(BlockHeader) + size;
    size_t align = sizeof(void *);
    size_t aligned_total = (total + align - 1) & ~(align - 1);

    if (a->used + aligned_total > a->capacity) {
        return 0; /* Not enough memory. */
    }

    /* Layout the block. */
    uint8_t *block_ptr = a->memory + a->used;
    BlockHeader *hdr = (BlockHeader *)block_ptr;
    hdr->size = size;
    hdr->handle = handle;

    /* Record payload offset for the handle. */
    a->handle_table[handle] = a->used + sizeof(BlockHeader);
    a->handle_used[handle] = true;

    /* Advance used pointer. */
    a->used += aligned_total;

    return handle;
}

/* Free a block identified by handle. */
void allocator_free(Allocator *a, size_t handle) {
    if (!a || handle == 0 || handle >= MAX_HANDLES) {
        return;
    }
    if (!a->handle_used[handle]) {
        return; /* Already free. */
    }
    a->handle_used[handle] = false;
    a->handle_table[handle] = 0;
    /* Physical memory is reclaimed only during compaction. */
}

/* Retrieve pointer to payload. */
void *allocator_get_ptr(Allocator *a, size_t handle) {
    if (!a || handle == 0 || handle >= MAX_HANDLES) {
        return NULL;
    }
    if (!a->handle_used[handle]) {
        return NULL;
    }
    size_t offset = a->handle_table[handle];
    if (offset == 0 || offset > a->capacity) {
        return NULL;
    }
    return (void *)(a->memory + offset);
}

/* Compaction algorithm. */
void allocator_compact(Allocator *a) {
    if (!a) {
        return;
    }

    size_t read_offset = 0;
    size_t write_offset = 0;
    const size_t align = sizeof(void *);

    while (read_offset < a->used) {
        BlockHeader *hdr = (BlockHeader *)(a->memory + read_offset);
        size_t block_total = sizeof(BlockHeader) + hdr->size;
        size_t aligned_total = (block_total + align - 1) & ~(align - 1);

        if (a->handle_used[hdr->handle]) {
            /* Live block: move it if necessary. */
            if (read_offset != write_offset) {
                memmove(a->memory + write_offset, a->memory + read_offset, aligned_total);
                /* Update handle table to new payload offset. */
                a->handle_table[hdr->handle] = write_offset + sizeof(BlockHeader);
            } else {
                /* No move needed; just ensure table is correct. */
                a->handle_table[hdr->handle] = write_offset + sizeof(BlockHeader);
            }
            write_offset += aligned_total;
        }
        /* If the block is dead, we simply skip it; its memory will be overwritten. */
        read_offset += aligned_total;
    }

    a->used = write_offset;
}

/* End of engine.c */
