#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>

#include "types.h"
#include <stdio.h>
#include <assert.h>
#include <threads.h>

#define NUM_THREADS 4
#define INCREMENTS_PER_THREAD 100000
#define TABLE_CAPACITY 1024
#define KMER_LEN 3

/* Test data – a small alphabet to generate many collisions */
static const char *test_kmers[] = {
    "AAA", "AAC", "AAG", "AAT",
    "ACA", "ACC", "ACG", "ACT",
    "AGA", "AGC", "AGG", "AGT",
    "ATA", "ATC", "ATG", "ATT"
};
static const size_t NUM_KMERS = sizeof(test_kmers) / sizeof(test_kmers[0]);

typedef struct {
    KmerTable *table;
    size_t thread_id;
} ThreadArg;

/* Each thread increments every k‑mer a fixed number of times */
static int thread_func(void *arg) {
    ThreadArg *targ = (ThreadArg *)arg;
    for (size_t i = 0; i < INCREMENTS_PER_THREAD; ++i) {
        for (size_t j = 0; j < NUM_KMERS; ++j) {
            kmer_increment(targ->table, test_kmers[j], KMER_LEN);
        }
    }
    return 0;
}

/* Verify that the final counts match the expected value */
static void run_tests(void) {
    KmerTable *tbl = kmer_table_create(TABLE_CAPACITY);
    assert(tbl != NULL);

    thrd_t threads[NUM_THREADS];
    ThreadArg args[NUM_THREADS];

    for (size_t i = 0; i < NUM_THREADS; ++i) {
        args[i].table = tbl;
        args[i].thread_id = i;
        int rc = thrd_create(&threads[i], thread_func, &args[i]);
        assert(rc == thrd_success);
    }

    for (size_t i = 0; i < NUM_THREADS; ++i) {
        int rc = thrd_join(threads[i], NULL);
        assert(rc == thrd_success);
    }

    uint64_t expected = (uint64_t)NUM_THREADS * INCREMENTS_PER_THREAD;
    for (size_t i = 0; i < NUM_KMERS; ++i) {
        uint64_t cnt = kmer_get_count(tbl, test_kmers[i], KMER_LEN);
        assert(cnt == expected);
        printf("K‑mer %s : %llu (expected %llu)\n",
               test_kmers[i],
               (unsigned long long)cnt,
               (unsigned long long)expected);
    }

    /* Edge‑case checks */
    assert(kmer_get_count(tbl, "XYZ", 3) == 0);          /* absent k‑mer */
    kmer_increment(tbl, "XYZ", 3);
    assert(kmer_get_count(tbl, "XYZ", 3) == 1);          /* newly added */

    kmer_table_destroy(tbl);
    printf("All unit tests passed.\n");
}

int main(void) {
    run_tests();
    return 0;
}
