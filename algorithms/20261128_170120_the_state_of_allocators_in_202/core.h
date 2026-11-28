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
 * @brief Initialise the global allocator with a pre‑allocated buffer.
 *
 * @param buffer Pointer to a memory region that will back the allocator.
 * @param size   Size of the region in bytes.
 * @return true  on success, false if the allocator was already initialised
 *               or if parameters are invalid.
 */
bool allocator_init(void *buffer, size_t size);

/**
 * @brief Allocate a block of memory with the requested size and alignment.
 *
 * @param size   Number of bytes requested.
 * @param align  Desired alignment; must be a power of two.
 * @return Pointer to the allocated memory, or NULL on failure.
 */
void *allocator_alloc(size_t size, size_t align);

/**
 * @brief Reset the allocator, discarding all previously allocated blocks.
 *
 * This operation is safe only when no allocated blocks are in use.
 */
void allocator_reset(void);

/**
 * @brief Query the remaining free bytes in the allocator.
 *
 * @return Number of bytes still available for allocation.
 */
size_t allocator_remaining(void);

#ifdef __cplusplus
}
#endif
