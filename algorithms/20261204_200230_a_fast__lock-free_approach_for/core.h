#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdint.h>

#pragma once
#include "types.h"

void kmc_init(size_t capacity);                         // capacity must be power of two
void kmc_destroy(void);
void kmc_add(uint64_t kmer);                            // lock‑free insert / increment
uint64_t kmc_get(uint64_t kmer);                        // 0 if absent
size_t kmc_total_counts(void);                          // sum of all counters
size_t kmc_capacity(void);
void kmc_iterate(void (*cb)(uint64_t key, uint64_t count, void *ctx), void *ctx);
