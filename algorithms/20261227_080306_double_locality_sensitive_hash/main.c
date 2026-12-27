#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>

#include "types.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

int main(void) {
    // Seed the standard RNG for reproducibility
    srand(1);

    // Basic test parameters
    size_t m = 1024; // bits per family
    size_t k = 4;    // hash functions per family
    size_t d = 3;    // dimension of vectors

    LSHBloomFilter filter;
    assert(lshbloom_init(&filter, m, k, d));

    // Insert known vectors
    uint64_t v1[3] = {1, 2, 3};
    uint64_t v2[3] = {4, 5, 6};
    lshbloom_insert(&filter, v1);
    lshbloom_insert(&filter, v2);

    // Query inserted vectors
    assert(lshbloom_query(&filter, v1));
    assert(lshbloom_query(&filter, v2));

    // Query unknown vector
    uint64_t v3[3] = {7, 8, 9};
    bool present = lshbloom_query(&filter, v3);
    printf("v3 present: %s\n", present ? "yes" : "no");

    // Test false positive rate
    size_t num_insert = 1000;
    size_t num_query = 1000;
    uint64_t *random_vectors = malloc(num_insert * d * sizeof(uint64_t));
    assert(random_vectors);
    for (size_t i = 0; i < num_insert * d; ++i) {
        random_vectors[i] = (uint64_t)rand();
    }
    for (size_t i = 0; i < num_insert; ++i) {
        lshbloom_insert(&filter, &random_vectors[i * d]);
    }

    size_t false_positives = 0;
    for (size_t i = 0; i < num_query; ++i) {
        uint64_t vec[d];
        for (size_t j = 0; j < d; ++j) {
            vec[j] = (uint64_t)rand();
        }
        if (lshbloom_query(&filter, vec)) {
            false_positives++;
        }
    }
    printf("False positives: %zu out of %zu (%.2f%%)\n",
           false_positives, num_query,
           (double)false_positives / num_query * 100.0);

    free(random_vectors);
    lshbloom_free(&filter);
    return 0;
}
