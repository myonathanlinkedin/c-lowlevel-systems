#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#pragma once

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

/* Simple container for SIMD packing parameters */
typedef struct {
    const float *source;      /* Pointer to original data array */
    const size_t *indices;    /* Array of indices to gather/scatter */
    size_t count;             /* Number of elements to pack/unpack */
    float *packed;            /* Destination/source for packed data */
} simd_pack_t;
