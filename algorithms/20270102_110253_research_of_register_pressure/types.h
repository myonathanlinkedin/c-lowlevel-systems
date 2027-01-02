#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#pragma once

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <assert.h>

/* Operation type for the synthetic loop */
typedef enum {
    OP_SUM,        /* Compute sum of elements */
    OP_PRODUCT     /* Compute product of elements */
} OpType;

/* Configuration describing the loop to be optimized */
typedef struct {
    const int *data;   /* Pointer to input array (must remain valid) */
    size_t length;     /* Number of elements in the array */
    OpType op;         /* Operation to perform on each element */
} LoopConfig;

/* Result of the unroll‑factor decision process */
typedef struct {
    size_t unroll_factor;   /* Chosen unroll factor (>=1) */
    size_t registers_used; /* Estimated number of registers required */
} UnrollDecision;

/* Public API ----------------------------------------------------------- */

/**
 * @brief Compute the loop result using a specific unroll factor.
 *
 * The function implements a simple unrolled loop for the operation
 * described in @p cfg.  The result is stored in @p out_result.
 *
 * @param cfg            Pointer to a valid LoopConfig (non‑NULL).
 * @param unroll_factor  Desired unroll factor (must be >= 1).
 * @param out_result     Pointer to an int where the result will be stored.
 *
 * @return true  on success.
 * @return false if parameters are invalid (e.g. unroll_factor == 0).
 */
bool compute_loop(const LoopConfig *cfg, size_t unroll_factor, int *out_result);

/**
 * @brief Choose an unroll factor that respects a register‑pressure budget.
 *
 * The heuristic assumes that each unrolled iteration needs one temporary
 * register per live value plus one accumulator.  The estimate is
 *   registers = 1 (accumulator) + unroll_factor (temporaries)
 *
 * The function returns the largest factor <= max_registers‑1 that also
 * divides the loop length (or the nearest smaller factor if none divide).
 *
 * @param cfg            Pointer to a valid LoopConfig (non‑NULL).
 * @param max_registers  Upper bound on registers the compiler may allocate.
 *
 * @return UnrollDecision describing the chosen factor and its register cost.
 */
UnrollDecision select_unroll_factor(const LoopConfig *cfg, size_t max_registers);
