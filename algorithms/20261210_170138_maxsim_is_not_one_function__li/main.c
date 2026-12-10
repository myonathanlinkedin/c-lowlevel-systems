#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#include "types.h"
#include <stdio.h>
#include <assert.h>
#include <math.h>

/* Helper to compare floating point values within a tolerance */
static bool double_eq(double a, double b, double eps)
{
    return fabs(a - b) < eps;
}

/* Unit test 1: trivial case, size = 0 */
static void test_zero_size(void)
{
    LirkConfig cfg = { .size = 0, .stride = 5, .repetitions = 3 };
    LirkResult res;
    lirk_run(&cfg, &res);
    assert(res.checksum == 0);
}

/* Unit test 2: stride larger than size (no interaction) */
static void test_stride_gt_size(void)
{
    LirkConfig cfg = { .size = 4, .stride = 10, .repetitions = 1 };
    LirkResult res;
    lirk_run(&cfg, &res);
    /* Initial array: [0,1,2,3]; no element has a predecessor stride steps back */
    uint64_t expected_checksum = 0 + 1 + 2 + 3;
    assert(res.checksum == expected_checksum);
}

/* Unit test 3: basic interaction, stride = 1, repetitions = 1
   After kernel: each element becomes sum of all previous elements + itself.
   This yields the sequence of triangular numbers.
   For size = 5: initial [0,1,2,3,4]
   After kernel: [0,1,3,6,10] -> checksum = 20 */
static void test_stride_one_once(void)
{
    LirkConfig cfg = { .size = 5, .stride = 1, .repetitions = 1 };
    LirkResult res;
    lirk_run(&cfg, &res);
    uint64_t expected_checksum = 0 + 1 + 3 + 6 + 10; /* 20 */
    assert(res.checksum == expected_checksum);
}

/* Unit test 4: stride = 2, repetitions = 2
   Manual calculation:
   Initial: [0,1,2,3,4,5]
   After 1st pass (stride 2):
       i=2: data[2] += data[0] -> 2+0 = 2
       i=3: data[3] += data[1] -> 3+1 = 4
       i=4: data[4] += data[2] -> 4+2 = 6
       i=5: data[5] += data[3] -> 5+4 = 9
   Array after 1st: [0,1,2,4,6,9]
   After 2nd pass:
       i=2: data[2] += data[0] -> 2+0 = 2
       i=3: data[3] += data[1] -> 4+1 = 5
       i=4: data[4] += data[2] -> 6+2 = 8
       i=5: data[5] += data[3] -> 9+5 = 14
   Final array: [0,1,2,5,8,14] -> checksum = 30 */
static void test_stride_two_twice(void)
{
    LirkConfig cfg = { .size = 6, .stride = 2, .repetitions = 2 };
    LirkResult res;
    lirk_run(&cfg, &res);
    uint64_t expected_checksum = 0 + 1 + 2 + 5 + 8 + 14; /* 30 */
    assert(res.checksum == expected_checksum);
}

/* Unit test 5: stride = 0 (treated as 1) */
static void test_stride_zero(void)
{
    LirkConfig cfg = { .size = 4, .stride = 0, .repetitions = 1 };
    LirkResult res;
    lirk_run(&cfg, &res);
    /* Same as stride=1 case */
    uint64_t expected_checksum = 0 + 1 + 3 + 6; /* 10 */
    assert(res.checksum == expected_checksum);
}

/* Demo driver */
int main(void)
{
    /* Run unit tests */
    test_zero_size();
    test_stride_gt_size();
    test_stride_one_once();
    test_stride_two_twice();
    test_stride_zero();

    /* Simple demonstration */
    LirkConfig demo_cfg = { .size = 10, .stride = 3, .repetitions = 5 };
    LirkResult demo_res;
    lirk_run(&demo_cfg, &demo_res);
    printf("Demo LIRK run:\n");
    printf("  Size        : %zu\n", demo_cfg.size);
    printf("  Stride      : %zu\n", demo_cfg.stride);
    printf("  Repetitions : %zu\n", demo_cfg.repetitions);
    printf("  Checksum    : %llu\n", (unsigned long long)demo_res.checksum);
    printf("  Elapsed sec : %.6f\n", demo_res.elapsed_sec);

    /* Verify that elapsed time is non‑negative (always true) */
    assert(demo_res.elapsed_sec >= 0.0);

    return 0;
}
