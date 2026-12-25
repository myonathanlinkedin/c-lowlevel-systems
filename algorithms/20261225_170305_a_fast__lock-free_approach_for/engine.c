#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>

#include "types.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <assert.h>

/* Simple 64‑bit FNV‑1a hash for strings */
static uint64_t hash_fnv1a(const char *data, size_t len) {
    uint64_t hash = 14695981039346656037ULL;
    for (size_t i = 0; i < len; ++i) {
        hash ^= (unsigned char)data[i];
        hash *= 1099511628211ULL;
    }
    return hash;
}

/* Create a lock‑free hash table. Capacity is rounded up to the next power of two. */
KmerTable *kmer_table_create(size_t capacity) {
    /* capacity must be >0 */
    assert(capacity > 0);
    /* round up to power of two */
    size_t pow2 = 1;
    while (pow2 < capacity) {
        pow2 <<= 1;
    }
    KmerTable *tbl = malloc(sizeof(KmerTable));
    if (!tbl) return NULL;
    tbl->capacity = pow2;
    tbl->buckets = calloc(pow2, sizeof(_Atomic(KmerEntry *)));
    if (!tbl->buckets) {
        free(tbl);
        return NULL;
    }
    for (size_t i = 0; i < pow2; ++i) {
        atomic_init(&tbl->buckets[i], NULL);
    }
    return tbl;
}

/* Destroy the table and free all entries */
void kmer_table_destroy(KmerTable *table) {
    if (!table) return;
    for (size_t i = 0; i < table->capacity; ++i) {
        KmerEntry *node = atomic_load(&table->buckets[i]);
        while (node) {
            KmerEntry *next = node->next;
            free(node);
            node = next;
        }
    }
    free(table->buckets);
    free(table);
}

/* Increment the counter for a given k‑mer in a lock‑free manner */
void kmer_increment(KmerTable *table, const char *seq, size_t k) {
    assert(table != NULL);
    assert(seq != NULL);
    assert(k > 0 && k <= KMER_MAX_LEN);

    uint64_t h = hash_fnv1a(seq, k);
    size_t idx = (size_t)(h & (table->capacity - 1));
    _Atomic(KmerEntry *) *bucket = &table->buckets[idx];

    /* Search existing chain */
    KmerEntry *head = atomic_load_explicit(bucket, memory_order_acquire);
    while (head) {
        if (head->key.len == k && memcmp(head->key.seq, seq, k) == 0) {
            atomic_fetch_add_explicit(&head->count, 1, memory_order_relaxed);
            return;
        }
        head = head->next;
    }

    /* Not found – create a new entry */
    KmerEntry *new_node = malloc(sizeof(KmerEntry));
    assert(new_node != NULL);
    memcpy(new_node->key.seq, seq, k);
    new_node->key.seq[k] = '\0';
    new_node->key.len = k;
    atomic_init(&new_node->count, 1);
    new_node->next = NULL;

    /* Insert at head using lock‑free compare‑exchange */
    KmerEntry *expected = atomic_load_explicit(bucket, memory_order_acquire);
    do {
        new_node->next = expected;
    } while (!atomic_compare_exchange_weak_explicit(
                 bucket,
                 &expected,
                 new_node,
                 memory_order_release,
                 memory_order_acquire));
}

/* Retrieve the current count for a given k‑mer (0 if absent) */
uint64_t kmer_get_count(const KmerTable *table, const char *seq, size_t k) {
    assert(table != NULL);
    assert(seq != NULL);
    assert(k > 0 && k <= KMER_MAX_LEN);

    uint64_t h = hash_fnv1a(seq, k);
    size_t idx = (size_t)(h & (table->capacity - 1));
    const _Atomic(KmerEntry *) *bucket = &table->buckets[idx];

    KmerEntry *head = atomic_load_explicit(bucket, memory_order_acquire);
    while (head) {
        if (head->key.len == k && memcmp(head->key.seq, seq, k) == 0) {
            return atomic_load_explicit(&head->count, memory_order_relaxed);
        }
        head = head->next;
    }
    return 0;
}
