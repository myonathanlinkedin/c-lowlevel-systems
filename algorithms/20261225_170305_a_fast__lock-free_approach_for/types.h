#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>

#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdatomic.h>
#include <stdbool.h>

/* Maximum supported k-mer length (excluding null terminator) */
#define KMER_MAX_LEN 31

/* Fixed‑size representation of a k‑mer */
typedef struct {
    char seq[KMER_MAX_LEN + 1];   /* null‑terminated */
    size_t len;                  /* actual length (k) */
} KmerKey;

/* Hash‑table entry */
typedef struct KmerEntry {
    KmerKey key;
    _Atomic uint64_t count;
    struct KmerEntry *next;
} KmerEntry;

/* Lock‑free hash table for k‑mer counting */
typedef struct {
    size_t capacity;                     /* number of buckets, power of two */
    _Atomic(KmerEntry *) *buckets;       /* array of atomic bucket heads */
} KmerTable;

/* Public API */
#ifdef __cplusplus
extern "C" {
#endif

KmerTable *kmer_table_create(size_t capacity);
void kmer_table_destroy(KmerTable *table);
void kmer_increment(KmerTable *table, const char *seq, size_t k);
uint64_t kmer_get_count(const KmerTable *table, const char *seq, size_t k);

#ifdef __cplusplus
}
#endif
