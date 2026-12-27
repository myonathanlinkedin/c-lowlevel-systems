#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>

#include "types.h"
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

// Simple splitmix64 PRNG for deterministic seed generation
static uint64_t global_seed = 88172645463393265ULL;
static inline uint64_t splitmix64(void) {
    uint64_t z = (global_seed += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

// 64-bit FNV-1a hash
static inline uint64_t fnv1a_hash(const uint64_t *data, size_t len) {
    const uint64_t FNV_OFFSET = 14695981039346656037ULL;
    const uint64_t FNV_PRIME  = 1099511628211ULL;
    uint64_t hash = FNV_OFFSET;
    for (size_t i = 0; i < len; ++i) {
        hash ^= data[i];
        hash *= FNV_PRIME;
    }
    return hash;
}

// Hash with an additional seed
static inline uint64_t hash_with_seed(const uint64_t *data, size_t len, uint64_t seed) {
    uint64_t h = fnv1a_hash(data, len);
    h ^= seed;
    h *= 0x9E3779B97F4A7C15ULL; // mix
    return h;
}

// Bit manipulation helpers
static inline void set_bit(uint64_t *array, size_t pos) {
    array[pos >> 6] |= (1ULL << (pos & 63));
}

static inline bool get_bit(const uint64_t *array, size_t pos) {
    return (array[pos >> 6] >> (pos & 63)) & 1ULL;
}

// Initialize the filter
bool lshbloom_init(LSHBloomFilter *filter, size_t m, size_t k, size_t d) {
    if (!filter || m == 0 || k == 0 || d == 0) return false;
    size_t array_len = (m + 63) >> 6; // number of uint64_t words
    filter->bit_array1 = calloc(array_len, sizeof(uint64_t));
    filter->bit_array2 = calloc(array_len, sizeof(uint64_t));
    if (!filter->bit_array1 || !filter->bit_array2) {
        free(filter->bit_array1);
        free(filter->bit_array2);
        return false;
    }
    filter->seeds1 = malloc(k * sizeof(uint64_t));
    filter->seeds2 = malloc(k * sizeof(uint64_t));
    if (!filter->seeds1 || !filter->seeds2) {
        free(filter->bit_array1);
        free(filter->bit_array2);
        free(filter->seeds1);
        free(filter->seeds2);
        return false;
    }
    for (size_t i = 0; i < k; ++i) {
        filter->seeds1[i] = splitmix64();
        filter->seeds2[i] = splitmix64();
    }
    filter->m = m;
    filter->k = k;
    filter->d = d;
    return true;
}

// Free resources
void lshbloom_free(LSHBloomFilter *filter) {
    if (!filter) return;
    free(filter->bit_array1);
    free(filter->bit_array2);
    free(filter->seeds1);
    free(filter->seeds2);
    filter->bit_array1 = NULL;
    filter->bit_array2 = NULL;
    filter->seeds1 = NULL;
    filter->seeds2 = NULL;
}

// Insert a vector
void lshbloom_insert(LSHBloomFilter *filter, const uint64_t *data) {
    assert(filter && data);
    for (size_t i = 0; i < filter->k; ++i) {
        uint64_t h = hash_with_seed(data, filter->d, filter->seeds1[i]);
        size_t pos = h % filter->m;
        set_bit(filter->bit_array1, pos);
    }
    for (size_t i = 0; i < filter->k; ++i) {
        uint64_t h = hash_with_seed(data, filter->d, filter->seeds2[i]);
        size_t pos = h % filter->m;
        set_bit(filter->bit_array2, pos);
    }
}

// Query a vector
bool lshbloom_query(const LSHBloomFilter *filter, const uint64_t *data) {
    assert(filter && data);
    for (size_t i = 0; i < filter->k; ++i) {
        uint64_t h = hash_with_seed(data, filter->d, filter->seeds1[i]);
        size_t pos = h % filter->m;
        if (!get_bit(filter->bit_array1, pos)) return false;
    }
    for (size_t i = 0; i < filter->k; ++i) {
        uint64_t h = hash_with_seed(data, filter->d, filter->seeds2[i]);
        size_t pos = h % filter->m;
        if (!get_bit(filter->bit_array2, pos)) return false;
    }
    return true;
}
