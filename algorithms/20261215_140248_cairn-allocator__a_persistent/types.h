#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>

#pragma once

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

/* Alignment for all allocations (must be power of two) */
#define CAIRN_ALIGN 8U

/* Total size of the persistent arena (1 MiB) */
#define CAIRN_ARENA_SIZE (1024U * 1024U)

/* Block header stored inside the arena */
typedef struct CairnBlockHeader {
    size_t size;                     /* Size of the user payload (bytes) */
    bool   free;                     /* Is this block free? */
    struct CairnBlockHeader* next;  /* Next free block (valid only if free) */
} CairnBlockHeader;

/* Public API */
#ifdef __cplusplus
extern "C" {
#endif

/* Initialise the allocator. Must be called before any other operation. */
void cairn_init(void);

/* Allocate a block of at least `size` bytes. Returns NULL on failure. */
void* cairn_alloc(size_t size);

/* Release a previously allocated block. Undefined behaviour if ptr is invalid. */
void cairn_free(void* ptr);

/* Debug helper: prints the current free‑list layout to stdout. */
void cairn_dump(void);

#ifdef __cplusplus
}
#endif
