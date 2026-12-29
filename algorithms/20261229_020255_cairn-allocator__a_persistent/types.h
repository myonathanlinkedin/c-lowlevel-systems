#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>

#pragma once

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

/* CairnAllocator: a simple persistent bump allocator.
 *
 *  buffer   – in‑memory copy of the persistent region.
 *  capacity – total size of the region in bytes.
 *  offset   – current allocation cursor (bytes used).
 *  filepath – path to the backing file.
 *  dirty    – true if buffer has been modified since last sync.
 */
typedef struct {
    uint8_t *buffer;
    size_t   capacity;
    size_t   offset;
    const char *filepath;
    bool     dirty;
} CairnAllocator;

/* Initialise the allocator.
 *  - path: file used for persistence (created if missing).
 *  - capacity: size of the persistent region (bytes).
 * Returns true on success, false on failure.
 */
bool cairn_init(CairnAllocator *alloc, const char *path, size_t capacity);

/* Allocate a block of memory from the allocator.
 *  - size: requested size in bytes (must be >0).
 * Returns a pointer to the allocated block, or NULL on failure.
 * The returned pointer is 8‑byte aligned.
 */
void *cairn_alloc(CairnAllocator *alloc, size_t size);

/* Reset the allocator to an empty state.
 *  All previously allocated blocks become invalid.
 *  The underlying persistent file is NOT modified until cairn_sync().
 */
void cairn_reset(CairnAllocator *alloc);

/* Write the in‑memory buffer back to the backing file.
 * Returns true on success, false on failure.
 */
bool cairn_sync(CairnAllocator *alloc);

/* Release all resources held by the allocator.
 * The buffer is synchronised (if dirty) before being freed.
 */
void cairn_destroy(CairnAllocator *alloc);
