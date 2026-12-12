#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

/* Modulus used for all arithmetic to keep values in 32‑bit range */
#define CASCADE_MODULO 1000000007U

/* Compute the cascade transformation.
 *
 * Parameters
 * ----------
 *   input   : pointer to the input array (length elements)
 *   output  : pointer to the output array (length elements)
 *   length  : number of elements in the arrays
 *   stages  : number of cascade stages (may be zero)
 *
 * The algorithm multiplies each element by (stage+1) at each stage,
 * i.e. the final factor is stages! (factorial) modulo CASCADE_MODULO.
 *
 * Preconditions
 *  - input and output must point to valid memory of at least `length` elements.
 *  - length may be zero; in that case the function does nothing.
 */
void cascade_compute(const int32_t *input,
                     int32_t *output,
                     size_t length,
                     size_t stages);

/* Run a simple benchmark of the cascade kernel.
 *
 * Parameters
 * ----------
 *   length       : size of the data vector processed each run
 *   stages       : number of cascade stages
 *   repetitions  : how many times to repeat the computation for timing
 *
 * Returns
 * -------
 *   Elapsed CPU time in seconds (as measured by clock()).
 *
 * The function allocates a temporary input vector filled with a deterministic
 * pattern, runs `cascade_compute` `repetitions` times and returns the total
 * elapsed time divided by repetitions.
 */
double cascade_benchmark(size_t length,
                         size_t stages,
                         size_t repetitions);
