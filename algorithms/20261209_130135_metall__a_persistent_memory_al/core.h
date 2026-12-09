#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#pragma once
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Initialize (or reopen) a persistent allocator backed by *path*.
 * *size* is the total region size (must be >= sizeof(size_t)).
 * Returns NULL on failure. */
PersistentAllocator* pa_init(const char *path, size_t size);

/* Allocate *size* bytes from the persistent region.
 * Returns NULL on failure or if size==0. */
void* pa_alloc(PersistentAllocator *pa, size_t size);

/* Flush in‑memory state to the backing file.
 * Returns true on success. */
bool pa_sync(PersistentAllocator *pa);

/* Release resources; automatically syncs. */
void pa_destroy(PersistentAllocator *pa);

#ifdef __cplusplus
}
#endif
