#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>

#include "types.h"
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <time.h>

/* Internal helper: compute a simple checksum (sum of all elements) */
static uint64_t compute_checksum(const uint64_t *data, size_t n)
{
    uint64_t sum = 0;
    for (size_t i = 0; i < n; ++i) {
        sum += data[i];
    }
    return sum;
}

/* Internal kernel: each element adds the value of the element that is
   'stride' positions before it (if such an element exists). This models a
   "late interaction" where data from earlier iterations influences later ones. */
static void lirk_kernel(uint64_t *data, size_t size, size_t stride)
{
    assert(data != NULL);
    assert(stride > 0);
    for (size_t i = stride; i < size; ++i) {
        data[i] += data[i - stride];
    }
}

/* Public entry point */
void lirk_run(const LirkConfig *cfg, LirkResult *res)
{
    assert(cfg != NULL);
    assert(res != NULL);
    assert(cfg->size <= SIZE_MAX / sizeof(uint64_t)); /* overflow guard */

    /* Normalise parameters */
    size_t size = cfg->size;
    size_t stride = cfg->stride ? cfg->stride : 1;   /* treat 0 as 1 */
    size_t reps = cfg->repetitions;

    /* Allocate and initialise the data array */
    uint64_t *data = NULL;
    if (size > 0) {
        data = (uint64_t *)malloc(size * sizeof(uint64_t));
        assert(data != NULL);
        for (size_t i = 0; i < size; ++i) {
            data[i] = (uint64_t)i;   /* deterministic initialisation */
        }
    }

    /* Timing (optional, but deterministic for unit tests) */
    clock_t start = clock();

    for (size_t r = 0; r < reps; ++r) {
        if (size > 0) {
            lirk_kernel(data, size, stride);
        }
    }

    clock_t end = clock();

    /* Populate result */
    res->checksum = (size > 0) ? compute_checksum(data, size) : 0;
    res->elapsed_sec = ((double)(end - start)) / CLOCKS_PER_SEC;

    /* Clean up */
    free(data);
}
