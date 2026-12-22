#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>

#pragma once
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Initialize a lock‑free stack.
 */
void lf_stack_init(lf_stack_t* stack);

/**
 * Push a node onto the stack.
 * The caller must ensure that `node` is a valid, non‑NULL pointer.
 * Memory reclamation of `node` is the caller's responsibility.
 */
void lf_stack_push(lf_stack_t* stack, lf_node_t* node);

/**
 * Pop a node from the stack.
 * Returns NULL if the stack is empty.
 * The returned node must be reclaimed by the caller.
 */
lf_node_t* lf_stack_pop(lf_stack_t* stack);

#ifdef __cplusplus
}
#endif
