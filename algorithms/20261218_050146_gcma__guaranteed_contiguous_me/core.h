#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#pragma once
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialise a GCMA arena.
 *
 * @param arena      Pointer to an uninitialised GcmaArena structure.
 * @param capacity   Size of the backing buffer in bytes.
 * @param alignment  Desired alignment for all allocations (must be power of two).
 * @return true on success, false on allocation failure or invalid parameters.
 *
 * The function allocates a contiguous buffer using malloc. The caller must
 * later invoke gcma_destroy() to free the backing storage.
 */
bool gcma_init(GcmaArena *arena, size_t capacity, size_t alignment);

/**
 * @brief Release the backing storage of an arena.
 *
 * After this call the arena must not be used unless re‑initialised.
 */
void gcma_destroy(GcmaArena *arena);

/**
 * @brief Allocate a contiguous block from the arena.
 *
 * @param arena Pointer to an initialised arena.
 * @param size  Requested size in bytes.
 * @return Pointer to a memory block aligned to arena->alignment,
 *         or NULL if insufficient space remains.
 *
 * Allocation is O(1) and never moves previously allocated blocks.
 */
void *gcma_alloc(GcmaArena *arena, size_t size);

/**
 * @brief Reset the arena, making all previously allocated memory
 *        available again. Does not free the backing buffer.
 */
void gcma_reset(GcmaArena *arena);

#ifdef __cplusplus
}
#endif
