#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#pragma once

#include "types.h"

/* Packs elements from src according to indices into dst (contiguous buffer).
   Returns true on success, false if any index is out of bounds. */
bool pack_simd(const simd_pack_t *params, size_t src_len);

/* Unpacks elements from src (packed) back into dst according to indices.
   Returns true on success, false if any index is out of bounds. */
bool unpack_simd(const simd_pack_t *params, size_t dst_len);

/* Performs element‑wise addition on two packed buffers.
   The result is stored in out (must have at least params->count elements). */
void add_packed(const simd_pack_t *params_a,
                const simd_pack_t *params_b,
                float *out);
