#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>

#include "core.h"
#include <stdlib.h>
#include <assert.h>

static kmc_table_t g_table = {0};

static inline uint64_t hash_uint64(uint64_t x) {
    x ^= x >> 33;
    x *= 0xff51afd7ed558ccdULL;
    x ^= x >> 33;
    x *= 0xc4ceb9fe1a85ec53ULL;
    x ^= x >> 33;
    return x;
}

void kmc_init(size_t capacity) {
    assert(capacity && !(capacity & (capacity - 1))); // power of two
    g_table.buckets = calloc(capacity, sizeof(kmc_bucket_t));
    assert(g_table.buckets);
    g_table.capacity = capacity;
    g_table.empty_key = UINT64_MAX;
    for (size_t i = 0; i < capacity; ++i) {
        atomic_store(&g_table.buckets[i].key, g_table.empty_key);
        atomic_store(&g_table.buckets[i].count, 0);
    }
}

void kmc_destroy(void) {
    free(g_table.buckets);
    g_table.buckets = NULL;
    g_table.capacity = 0;
}

static kmc_bucket_t *probe_bucket(uint64_t kmer) {
    size_t mask = g_table.capacity - 1;
    size_t idx = (size_t)hash_uint64(kmer) & mask;
    for (;;) {
        kmc_bucket_t *b = &g_table.buckets[idx];
        uint64_t cur = atomic_load_explicit(&b->key, memory_order_acquire);
        if (cur == g_table.empty_key) {
            uint64_t expected = g_table.empty_key;
            if (atomic_compare_exchange_strong_explicit(
                    &b->key, &expected, kmer,
                    memory_order_acq_rel, memory_order_acquire)) {
                atomic_store_explicit(&b->count, 1, memory_order_release);
                return b;
            }
            /* another thread inserted; fall through */
        } else if (cur == kmer) {
            atomic_fetch_add_explicit(&b->count, 1, memory_order_relaxed);
            return b;
        }
        idx = (idx + 1) & mask; // linear probing
    }
}

void kmc_add(uint64_t kmer) {
    probe_bucket(kmer);
}

uint64_t kmc_get(uint64_t kmer) {
    size_t mask = g_table.capacity - 1;
    size_t idx = (size_t)hash_uint64(kmer) & mask;
    for (;;) {
        kmc_bucket_t *b = &g_table.buckets[idx];
        uint64_t cur = atomic_load_explicit(&b->key, memory_order_acquire);
        if (cur == g_table.empty_key) return 0;
        if (cur == kmer) return atomic_load_explicit(&b->count, memory_order_acquire);
        idx = (idx + 1) & mask;
    }
}

size_t kmc_total_counts(void) {
    size_t sum = 0;
    for (size_t i = 0; i < g_table.capacity; ++i) {
        uint64_t cur = atomic_load_explicit(&g_table.buckets[i].key, memory_order_acquire);
        if (cur != g_table.empty_key) {
            sum += (size_t)atomic_load_explicit(&g_table.buckets[i].count, memory_order_acquire);
        }
    }
    return sum;
}

size_t kmc_capacity(void) {
    return g_table.capacity;
}

void kmc_iterate(void (*cb)(uint64_t, uint64_t, void *), void *ctx) {
    for (size_t i = 0; i < g_table.capacity; ++i) {
        uint64_t cur = atomic_load_explicit(&g_table.buckets[i].key, memory_order_acquire);
        if (cur != g_table.empty_key) {
            uint64_t cnt = atomic_load_explicit(&g_table.buckets[i].count, memory_order_acquire);
            cb(cur, cnt, ctx);
        }
    }
}
