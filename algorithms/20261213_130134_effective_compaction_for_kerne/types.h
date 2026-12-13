#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>

#pragma once

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

/* Maximum number of simultaneous allocations.
   Adjust as needed for tests. */
#define MAX_HANDLES 1024

/* Memory block header placed before each allocated payload. */
typedef struct {
    size_t size;   /* Size of the payload in bytes. */
    size_t handle; /* Handle identifier associated with this block. */
} BlockHeader;

/* Core allocator structure. */
typedef struct {
    uint8_t *memory;          /* Raw memory pool. */
    size_t capacity;          /* Total size of the pool in bytes. */
    size_t used;              /* Offset of the first free byte (end of used region). */
    size_t handle_table[MAX_HANDLES]; /* Maps handle -> offset of payload (not header). */
    bool   handle_used[MAX_HANDLES];  /* Indicates whether a handle is active. */
} Allocator;

/* Public API */
#ifdef __cplusplus
extern "C" {
#endif

/* Initialise an allocator with the given capacity (bytes). Returns true on success. */
bool allocator_init(Allocator *a, size_t capacity);

/* Release all resources owned by the allocator. */
void allocator_destroy(Allocator *a);

/* Allocate a block of `size` bytes. Returns a non‑zero handle on success, 0 on failure. */
size_t allocator_alloc(Allocator *a, size_t size);

/* Free a previously allocated block identified by `handle`. No‑op if handle is invalid. */
void allocator_free(Allocator *a, size_t handle);

/* Retrieve a pointer to the payload associated with `handle`. Returns NULL if invalid. */
void *allocator_get_ptr(Allocator *a, size_t handle);

/* Perform compaction to eliminate fragmentation. All live objects are moved
   towards the beginning of the pool; handle table entries are updated accordingly. */
void allocator_compact(Allocator *a);

#ifdef __cplusplus
}
#endif
