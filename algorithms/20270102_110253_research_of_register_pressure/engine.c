#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>

#include "types.h"
#include <stddef.h>
#include <stdbool.h>

/* --------------------------------------------------------------------- */
/* Helper: estimate registers needed for a given unroll factor.          */
static size_t estimate_registers(size_t unroll_factor)
{
    /* One accumulator + one temporary per unrolled iteration */
    return 1 + unroll_factor;
}

/* --------------------------------------------------------------------- */
bool compute_loop(const LoopConfig *cfg, size_t unroll_factor, int *out_result)
{
    if (!cfg || !out_result || unroll_factor == 0) {
        return false;
    }

    const int *data = cfg->data;
    size_t n = cfg->length;
    OpType op = cfg->op;

    /* Initialize accumulator */
    int acc = (op == OP_SUM) ? 0 : 1;

    size_t i = 0;
    size_t stride = unroll_factor;

    /* Main unrolled loop */
    for (; i + stride <= n; i += stride) {
        /* Process 'stride' elements per iteration */
        if (op == OP_SUM) {
            int tmp0 = data[i];
            int tmp1 = data[i + 1];
            int tmp2 = data[i + 2];
            int tmp3 = data[i + 3];
            int tmp4 = data[i + 4];
            int tmp5 = data[i + 5];
            int tmp6 = data[i + 6];
            int tmp7 = data[i + 7];
            /* Guard against over‑reading when stride < 8 */
            switch (stride) {
                case 8: acc += tmp7; /* fallthrough */
                case 7: acc += tmp6; /* fallthrough */
                case 6: acc += tmp5; /* fallthrough */
                case 5: acc += tmp4; /* fallthrough */
                case 4: acc += tmp3; /* fallthrough */
                case 3: acc += tmp2; /* fallthrough */
                case 2: acc += tmp1; /* fallthrough */
                case 1: acc += tmp0; break;
                default: break;
            }
        } else { /* OP_PRODUCT */
            int tmp0 = data[i];
            int tmp1 = data[i + 1];
            int tmp2 = data[i + 2];
            int tmp3 = data[i + 3];
            int tmp4 = data[i + 4];
            int tmp5 = data[i + 5];
            int tmp6 = data[i + 6];
            int tmp7 = data[i + 7];
            switch (stride) {
                case 8: acc *= tmp7; /* fallthrough */
                case 7: acc *= tmp6; /* fallthrough */
                case 6: acc *= tmp5; /* fallthrough */
                case 5: acc *= tmp4; /* fallthrough */
                case 4: acc *= tmp3; /* fallthrough */
                case 3: acc *= tmp2; /* fallthrough */
                case 2: acc *= tmp1; /* fallthrough */
                case 1: acc *= tmp0; break;
                default: break;
            }
        }
    }

    /* Remainder loop for any leftover elements */
    for (; i < n; ++i) {
        if (op == OP_SUM) {
            acc += data[i];
        } else {
            acc *= data[i];
        }
    }

    *out_result = acc;
    return true;
}

/* --------------------------------------------------------------------- */
UnrollDecision select_unroll_factor(const LoopConfig *cfg, size_t max_registers)
{
    UnrollDecision decision = { .unroll_factor = 1, .registers_used = estimate_registers(1) };

    if (!cfg || max_registers < 2) {
        /* Minimum viable register budget is 2 (1 accumulator + 1 temp) */
        return decision;
    }

    size_t n = cfg->length;
    if (n == 0) {
        return decision;
    }

    /* Search for the largest factor that fits the register budget */
    size_t best_factor = 1;
    for (size_t factor = 2; factor <= n; ++factor) {
        size_t regs = estimate_registers(factor);
        if (regs > max_registers) {
            break; /* Exceeds budget – larger factors will only need more regs */
        }
        if (n % factor == 0) {
            best_factor = factor;
        }
    }

    decision.unroll_factor = best_factor;
    decision.registers_used = estimate_registers(best_factor);
    return decision;
}
