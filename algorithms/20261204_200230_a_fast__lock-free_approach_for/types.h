#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdatomic.h>

typedef struct {
    atomic_uint_fast64_t key;   // UINT64_MAX means empty
    atomic_uint_fast64_t count; // occurrence counter
} kmc_bucket_t;

typedef struct {
    kmc_bucket_t *buckets;
    size_t capacity;            // power‑of‑two
    uint64_t empty_key;         // sentinel value
} kmc_table_t;
