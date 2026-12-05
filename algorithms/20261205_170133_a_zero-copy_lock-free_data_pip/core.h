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

/**
 * Initialize a pipeline with the given capacity (must be power of two and >=2).
 * Returns true on success, false on allocation failure or invalid capacity.
 */
bool pipeline_init(pipeline_t *p, size_t capacity);

/**
 * Release resources held by the pipeline.
 */
void pipeline_destroy(pipeline_t *p);

/**
 * Push a data pointer into the pipeline.
 * Returns true on success, false if the pipeline is full.
 * The pointer is not copied; ownership is transferred to the pipeline.
 */
bool pipeline_push(pipeline_t *p, void *item);

/**
 * Pop a data pointer from the pipeline.
 * Returns true on success, false if the pipeline is empty.
 * The returned pointer is the same that was pushed (zero‑copy).
 */
bool pipeline_pop(pipeline_t *p, void **item);

#ifdef __cplusplus
}
#endif
