#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>

#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <threads.h>

#define KMER_LEN 5
#define TABLE_CAP (1U << 14)   // 16384, power of two

/* Encode a k‑mer (A,C,G,T) into 2‑bit representation, packed into uint64_t */
static uint64_t encode_kmer(const char *seq, size_t pos) {
    uint64_t code = 0;
    for (size_t i = 0; i < KMER_LEN; ++i) {
        uint64_t bits;
        switch (seq[pos + i]) {
            case 'A': case 'a': bits = 0; break;
            case 'C': case 'c': bits = 1; break;
            case 'G': case 'g': bits = 2; break;
            case 'T': case 't': bits = 3; break;
            default:            bits = 0; // treat unknown as A
        }
        code = (code << 2) | bits;
    }
    return code;
}

/* ---------- Thread worker ---------- */
typedef struct {
    const char *seq;
    size_t start;   // inclusive
    size_t end;     // exclusive (must be >= start)
} worker_arg_t;

static int worker(void *arg) {
    worker_arg_t *w = (worker_arg_t *)arg;
    for (size_t i = w->start; i + KMER_LEN <= w->end; ++i) {
        kmc_add(encode_kmer(w->seq, i));
    }
    return 0;
}

/* ---------- Reference implementation (single‑thread) ---------- */
static void reference_counts(const char *seq, size_t len,
                             uint64_t **out_keys, uint64_t **out_vals,
                             size_t *out_n) {
    size_t slots = 1U << 12; // 4096
    uint64_t *keys = calloc(slots, sizeof(uint64_t));
    uint64_t *cnts = calloc(slots, sizeof(uint64_t));
    for (size_t i = 0; i + KMER_LEN <= len; ++i) {
        uint64_t k = encode_kmer(seq, i);
        size_t idx = (size_t)(k * 11400714819323198485ull) & (slots - 1);
        while (keys[idx] && keys[idx] != k) idx = (idx + 1) & (slots - 1);
        if (!keys[idx]) keys[idx] = k;
        cnts[idx] += 1;
    }
    /* compact to dense arrays */
    size_t n = 0;
    for (size_t i = 0; i < slots; ++i) {
        if (keys[i]) ++n;
    }
    *out_keys = malloc(n * sizeof(uint64_t));
    *out_vals = malloc(n * sizeof(uint64_t));
    size_t pos = 0;
    for (size_t i = 0; i < slots; ++i) {
        if (keys[i]) {
            (*out_keys)[pos] = keys[i];
            (*out_vals)[pos] = cnts[i];
            ++pos;
        }
    }
    *out_n = n;
    free(keys);
    free(cnts);
}

/* ---------- Unit tests ---------- */
static void test_small(void) {
    const char *seq = "ACGTACGTAC";
    size_t len = strlen(seq);
    kmc_init(TABLE_CAP);
    for (size_t i = 0; i + KMER_LEN <= len; ++i) {
        kmc_add(encode_kmer(seq, i));
    }

    uint64_t *ref_keys = NULL, *ref_vals = NULL;
    size_t ref_n = 0;
    reference_counts(seq, len, &ref_keys, &ref_vals, &ref_n);
    assert(ref_n > 0);

    /* compare each entry from the lock‑free table with reference */
    size_t matches = 0;
    void compare_cb(uint64_t key, uint64_t cnt, void *ctx) {
        size_t *found = ctx;
        for (size_t i = 0; i < ref_n; ++i) {
            if (ref_keys[i] == key) {
                assert(ref_vals[i] == cnt);
                ++(*found);
                return;
            }
        }
        assert(0 && "key from table not found in reference");
    }
    kmc_iterate(compare_cb, &matches);
    assert(matches == ref_n);

    free(ref_keys);
    free(ref_vals);
    kmc_destroy();
}

static void test_parallel(void) {
    const char *seq =
        "ACGTACGTACGTACGTACGTACGTACGTACGTACGTACGTACGTACGTACGTACGT"
        "ACGTACGTACGTACGTACGTACGTACGTACGTACGTACGTACGTACGTACGTACGT";
    size_t len = strlen(seq);
    kmc_init(TABLE_CAP);
    const int NTHREADS = 4;
    thrd_t th[NTHREADS];
    worker_arg_t args[NTHREADS];
    size_t chunk = len / NTHREADS;

    for (int i = 0; i < NTHREADS; ++i) {
        args[i].seq = seq;
        args[i].start = i * chunk;
        args[i].end = (i == NTHREADS - 1) ? len : (i + 1) * chunk + KMER_LEN - 1;
        thrd_create(&th[i], worker, &args[i]);
    }
    for (int i = 0; i < NTHREADS; ++i) thrd_join(th[i], NULL);

    size_t expected = (len >= KMER_LEN) ? (len - KMER_LEN + 1) : 0;
    assert(kmc_total_counts() == expected);
    kmc_destroy();
}

/* ---------- Entry point ---------- */
int main(void) {
    test_small();
    test_parallel();
    printf("All tests passed.\n");
    return 0;
}
