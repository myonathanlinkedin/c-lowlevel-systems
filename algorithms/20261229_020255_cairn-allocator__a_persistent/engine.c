#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#include "types.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

/* Helper: round up to the nearest multiple of align (power of two). */
static size_t round_up(size_t value, size_t align) {
    assert((align & (align - 1)) == 0);               // align must be power of two
    return (value + (align - 1)) & ~(align - 1);
}

/* Initialise the allocator. */
bool cairn_init(CairnAllocator *alloc, const char *path, size_t capacity) {
    if (!alloc || !path || capacity == 0) {
        return false;
    }

    FILE *fp = fopen(path, "rb");
    if (fp) {
        /* Existing file – read its contents. */
        uint8_t *buf = (uint8_t *)malloc(capacity);
        if (!buf) {
            fclose(fp);
            return false;
        }
        size_t read = fread(buf, 1, capacity, fp);
        if (read != capacity) {
            /* If file is shorter, zero‑fill the remainder. */
            memset(buf + read, 0, capacity - read);
        }
        fclose(fp);
        alloc->buffer   = buf;
        alloc->capacity = capacity;
        alloc->offset   = 0;          // start fresh; persistent data is treated as raw bytes
        alloc->filepath = path;
        alloc->dirty    = false;
        return true;
    } else {
        /* No existing file – create a zero‑filled buffer and file. */
        uint8_t *buf = (uint8_t *)calloc(1, capacity);
        if (!buf) {
            return false;
        }
        fp = fopen(path, "wb");
        if (!fp) {
            free(buf);
            return false;
        }
        size_t written = fwrite(buf, 1, capacity, fp);
        fclose(fp);
        if (written != capacity) {
            free(buf);
            return false;
        }
        alloc->buffer   = buf;
        alloc->capacity = capacity;
        alloc->offset   = 0;
        alloc->filepath = path;
        alloc->dirty    = false;
        return true;
    }
}

/* Allocate memory from the bump allocator. */
void *cairn_alloc(CairnAllocator *alloc, size_t size) {
    if (!alloc || size == 0) {
        return NULL;
    }

    /* Align size to 8 bytes for deterministic pointer alignment. */
    size_t aligned = round_up(size, 8);
    size_t new_offset = alloc->offset + aligned;

    if (new_offset > alloc->capacity) {
        return NULL;    // out of memory
    }

    void *ptr = alloc->buffer + alloc->offset;
    alloc->offset = new_offset;
    alloc->dirty = true;
    return ptr;
}

/* Reset the allocator – discarding all allocations. */
void cairn_reset(CairnAllocator *alloc) {
    if (!alloc) {
        return;
    }
    alloc->offset = 0;
    alloc->dirty = true;
}

/* Synchronise the in‑memory buffer to the backing file. */
bool cairn_sync(CairnAllocator *alloc) {
    if (!alloc || !alloc->dirty) {
        return true;    // nothing to do
    }

    FILE *fp = fopen(alloc->filepath, "r+b");
    if (!fp) {
        return false;
    }
    size_t written = fwrite(alloc->buffer, 1, alloc->capacity, fp);
    fflush(fp);
    fclose(fp);
    if (written != alloc->capacity) {
        return false;
    }
    alloc->dirty = false;
    return true;
}

/* Destroy the allocator, flushing any pending changes. */
void cairn_destroy(CairnAllocator *alloc) {
    if (!alloc) {
        return;
    }
    cairn_sync(alloc);
    free(alloc->buffer);
    alloc->buffer   = NULL;
    alloc->capacity = 0;
    alloc->offset   = 0;
    alloc->filepath = NULL;
    alloc->dirty    = false;
}
