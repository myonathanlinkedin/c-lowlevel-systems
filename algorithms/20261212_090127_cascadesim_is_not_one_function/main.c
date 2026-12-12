#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>

#include "types.h"

#include <stdio.h>
#include <assert.h>
#include <stdlib.h>

/* Helper to compare two integer arrays. */
static void assert_arrays_equal(const int32_t *a,
                                const int32_t *b,
                                size_t length,
                                const char *msg)
{
    for (size_t i = 0; i < length; ++i) {
        if (a[i] != b[i]) {
            fprintf(stderr,
                    "Assertion failed (%s): index %zu, expected %d, got %d\n",
                    msg, i, a[i], b[i]);
            abort();
        }
    }
}

/* Unit‑test suite for cascade_compute. */
static void run_tests(void)
{
    /* Test 1: basic factorial factor (stages = 3). */
    {
        const size_t len = 5;
        const size_t stages = 3;               /* 3! = 6 */
        int32_t input[5] = {1, 2, 3, 4, 5};
        int32_t expected[5] = {6, 12, 18, 24, 30};
        int32_t output[5] = {0};

        cascade_compute(input, output, len, stages);
        assert_arrays_equal(expected, output, len, "basic factorial");
    }

    /* Test 2: zero stages – output must equal input. */
    {
        const size_t len = 4;
        const size_t stages = 0;
        int32_t input[4] = {7, 14, 21, 28};
        int32_t output[4] = {0};

        cascade_compute(input, output, len, stages);
        assert_arrays_equal(input, output, len, "zero stages");
    }

    /* Test 3: zero length – should not crash and leave output untouched. */
    {
        const size_t len = 0;
        const size_t stages = 5;
        int32_t *input = NULL;   /* no allocation needed */
        int32_t *output = NULL;  /* no allocation needed */

        /* The function must handle zero length gracefully. */
        cascade_compute(input, output, len, stages);
    }

    /* Test 4: modulo wrap‑around. */
    {
        const size_t len = 3;
        const size_t stages = 2;               /* factor = 2 */
        int32_t input[3] = {CASCADE_MODULO - 1, CASCADE_MODULO / 2, 0};
        int32_t expected[3] = {
            (int32_t)(((uint64_t)(CASCADE_MODULO - 1) * 2) % CASCADE_MODULO),
            (int32_t)(((uint64_t)(CASCADE_MODULO / 2) * 2) % CASCADE_MODULO),
            0
        };
        int32_t output[3] = {0};

        cascade_compute(input, output, len, stages);
        assert_arrays_equal(expected, output, len, "modulo wrap‑around");
    }

    /* Test 5: larger number of stages (factorial grows quickly). */
    {
        const size_t len = 2;
        const size_t stages = 10;              /* 10! mod MOD */
        uint32_t factor = 1;
        for (size_t i = 1; i <= stages; ++i) {
            factor = (uint32_t)(((uint64_t)factor * i) % CASCADE_MODULO);
        }
        int32_t input[2] = {123, 456};
        int32_t expected[2] = {
            (int32_t)(((uint64_t)input[0] * factor) % CASCADE_MODULO),
            (int32_t)(((uint64_t)input[1] * factor) % CASCADE_MODULO)
        };
        int32_t output[2] = {0};

        cascade_compute(input, output, len, stages);
        assert_arrays_equal(expected, output, len, "large stages factorial");
    }

    /* All tests passed. */
    printf("All unit tests passed.\n");
}

/* Demonstration driver – runs a small benchmark and prints the result. */
int main(void)
{
    run_tests();

    /* Simple benchmark parameters. */
    const size_t bench_len = 100000;   /* 100k elements */
    const size_t bench_stages = 5;     /* moderate depth */
    const size_t repetitions = 10;

    double avg_time = cascade_benchmark(bench_len, bench_stages, repetitions);
    printf("Benchmark: length=%zu, stages=%zu, repetitions=%zu -> avg %.6f s per run\n",
           bench_len, bench_stages, repetitions, avg_time);

    return 0;
}
