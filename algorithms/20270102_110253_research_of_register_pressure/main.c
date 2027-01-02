#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#include "types.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

/* Helper to generate a simple integer sequence */
static int *make_sequence(size_t n)
{
    int *arr = (int *)malloc(n * sizeof(int));
    assert(arr != NULL);
    for (size_t i = 0; i < n; ++i) {
        arr[i] = (int)(i + 1);   /* 1, 2, 3, … */
    }
    return arr;
}

/* Naïve reference implementation (no unrolling) */
static int reference_compute(const LoopConfig *cfg)
{
    const int *data = cfg->data;
    size_t n = cfg->length;
    OpType op = cfg->op;
    int acc = (op == OP_SUM) ? 0 : 1;
    for (size_t i = 0; i < n; ++i) {
        if (op == OP_SUM) {
            acc += data[i];
        } else {
            acc *= data[i];
        }
    }
    return acc;
}

/* Unit‑test driver */
int main(void)
{
    /* ----------------------------------------------------------------- */
    /* Test 1: correctness of compute_loop for various unroll factors   */
    size_t lengths[] = {0, 1, 5, 8, 13, 24};
    size_t unroll_factors[] = {1, 2, 3, 4, 5, 6, 7, 8};

    for (size_t li = 0; li < sizeof(lengths)/sizeof(lengths[0]); ++li) {
        size_t n = lengths[li];
        int *data = make_sequence(n);

        LoopConfig cfg = { .data = data, .length = n, .op = OP_SUM };
        int ref = reference_compute(&cfg);

        for (size_t ui = 0; ui < sizeof(unroll_factors)/sizeof(unroll_factors[0]); ++ui) {
            size_t uf = unroll_factors[ui];
            int out = 0;
            bool ok = compute_loop(&cfg, uf, &out);
            if (n == 0) {
                assert(ok && out == 0);
            } else {
                assert(ok && out == ref);
            }
        }

        free(data);
    }

    /* ----------------------------------------------------------------- */
    /* Test 2: product operation */
    {
        size_t n = 6;
        int *data = make_sequence(n);   /* 1..6, product = 720 */
        LoopConfig cfg = { .data = data, .length = n, .op = OP_PRODUCT };
        int ref = reference_compute(&cfg);
        assert(ref == 720);

        for (size_t uf = 1; uf <= 6; ++uf) {
            int out = 0;
            bool ok = compute_loop(&cfg, uf, &out);
            assert(ok && out == ref);
        }
        free(data);
    }

    /* ----------------------------------------------------------------- */
    /* Test 3: select_unroll_factor respects register budget */
    {
        size_t n = 24;
        int *data = make_sequence(n);
        LoopConfig cfg = { .data = data, .length = n, .op = OP_SUM };

        /* Budget that allows factor 8 (needs 9 registers) */
        UnrollDecision d1 = select_unroll_factor(&cfg, 10);
        assert(d1.unroll_factor == 8);
        assert(d1.registers_used == 9);

        /* Tight budget – only factor 4 fits (needs 5 registers) */
        UnrollDecision d2 = select_unroll_factor(&cfg, 5);
        assert(d2.unroll_factor == 4);
        assert(d2.registers_used == 5);

        /* Very tight budget – fall back to factor 1 */
        UnrollDecision d3 = select_unroll_factor(&cfg, 2);
        assert(d3.unroll_factor == 1);
        assert(d3.registers_used == 2);

        free(data);
    }

    /* ----------------------------------------------------------------- */
    /* Test 4: edge case – zero‑length loop */
    {
        int dummy = 0;
        LoopConfig cfg = { .data = &dummy, .length = 0, .op = OP_SUM };
        int out = -1;
        bool ok = compute_loop(&cfg, 3, &out);
        assert(ok && out == 0);
        UnrollDecision d = select_unroll_factor(&cfg, 4);
        assert(d.unroll_factor == 1);
    }

    /* ----------------------------------------------------------------- */
    printf("All unit tests passed.\n");
    return 0;
}
