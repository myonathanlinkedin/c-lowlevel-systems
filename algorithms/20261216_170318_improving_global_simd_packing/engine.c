#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#include "core.h"
#include <assert.h>
#include <stddef.h>

/* Helper to validate that all indices are within [0, limit). */
static bool validate_indices(const size_t *indices, size_t count, size_t limit) {
    for (size_t i = 0; i < count; ++i) {
        if (indices[i] >= limit) {
            return false;
        }
    }
    return true;
}

bool pack_simd(const simd_pack_t *params, size_t src_len) {
    assert(params != NULL);
    if (params->count == 0) {
        return true; /* Nothing to do */
    }
    assert(params->source != NULL);
    assert(params->indices != NULL);
    assert(params->packed != NULL);

    if (!validate_indices(params->indices, params->count, src_len)) {
        return false;
    }

    for (size_t i = 0; i < params->count; ++i) {
        size_t idx = params->indices[i];
        params->packed[i] = params->source[idx];
    }
    return true;
}

bool unpack_simd(const simd_pack_t *params, size_t dst_len) {
    assert(params != NULL);
    if (params->count == 0) {
        return true; /* Nothing to do */
    }
    assert(params->packed != NULL);
    assert(params->indices != NULL);
    assert(params->source != NULL); /* destination for scatter */

    if (!validate_indices(params->indices, params->count, dst_len)) {
        return false;
    }

    for (size_t i = 0; i < params->count; ++i) {
        size_t idx = params->indices[i];
        ((float *)params->source)[idx] = params->packed[i];
    }
    return true;
}

void add_packed(const simd_pack_t *params_a,
                const simd_pack_t *params_b,
                float *out) {
    assert(params_a != NULL && params_b != NULL && out != NULL);
    assert(params_a->count == params_b->count);
    size_t n = params_a->count;
    for (size_t i = 0; i < n; ++i) {
        out[i] = params_a->packed[i] + params_b->packed[i];
    }
}
