#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>

#pragma once
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    size_t m;                 // number of bits per family
    size_t k;                 // number of hash functions per family
    size_t d;                 // dimension of vectors
    uint64_t *bit_array1;     // bit array for family 1
    uint64_t *bit_array2;     // bit array for family 2
    uint64_t *seeds1;         // seeds for family 1
    uint64_t *seeds2;         // seeds for family 2
} LSHBloomFilter;

// Function prototypes
bool lshbloom_init(LSHBloomFilter *filter, size_t m, size_t k, size_t d);
void lshbloom_free(LSHBloomFilter *filter);
void lshbloom_insert(LSHBloomFilter *filter, const uint64_t *data);
bool lshbloom_query(const LSHBloomFilter *filter, const uint64_t *data);
