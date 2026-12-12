#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>

#include "types.h"

#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Internal helper: compute factorial modulo CASCADE_MODULO.
 * Used only for verification in unit tests; the main algorithm does not
 * rely on this helper.
 */
static uint32_t factorial_mod(size_t n)
{
    uint64_t acc = 1;
    for (size_t i = 1; i <= n; ++i) {
        acc = (acc * i) % CASCADE_MODULO;
    }
    return (uint32_t)acc;
}

/* Core implementation of the cascade kernel. */
void cascade_compute(const int32_t *input,
                     int32_t *output,
                     size_t length,
                     size_t stages)
{
    if (length == 0) {
        return;
    }

    /* Allocate two temporary buffers for ping‑pong computation. */
    int32_t *buf_a = (int32_t *)malloc(length * sizeof(int32_t));
    int32_t *buf_b = (int32_t *)malloc(length * sizeof(int32_t));
    if (!buf_a || !buf_b) {
        /* In a production setting we would propagate an error; for this
         * reference implementation we abort to keep the API simple. */
        abort();
    }

    /* Initialise buf_a with the input values. */
    memcpy(buf_a, input, length * sizeof(int32_t));

    int32_t *src = buf_a;
    int32_t *dst = buf_b;

    for (size_t stage = 0; stage < stages; ++stage) {
        uint32_t factor = (uint32_t)(stage + 1);   /* (stage+1) fits in 32‑bit */
        for (size_t i = 0; i < length; ++i) {
            uint64_t prod = (uint64_t)src[i] * factor;
            dst[i] = (int32_t)(prod % CASCADE_MODULO);
        }
        /* Swap source and destination buffers for the next stage. */
        int32_t *tmp = src;
        src = dst;
        dst = tmp;
    }

    /* After the loop, `src` points to the buffer holding the final result. */
    memcpy(output, src, length * sizeof(int32_t));

    free(buf_a);
    free(buf_b);
}

/* Benchmark driver – deterministic data, repeatable timing. */
double cascade_benchmark(size_t length,
                         size_t stages,
                         size_t repetitions)
{
    if (repetitions == 0) {
        return 0.0;
    }

    int32_t *input = (int32_t *)malloc(length * sizeof(int32_t));
    int32_t *output = (int32_t *)malloc(length * sizeof(int32_t));
    if (!input || !output) {
        abort();
    }

    /* Fill input with a simple pattern that does not overflow the modulo. */
    for (size_t i = 0; i < length; ++i) {
        input[i] = (int32_t)((i * 12345U) % CASCADE_MODULO);
    }

    clock_t start = clock();

    for (size_t r = 0; r < repetitions; ++r) {
        cascade_compute(input, output, length, stages);
    }

    clock_t end = clock();

    free(input);
    free(output);

    double elapsed_seconds = (double)(end - start) / (double)CLOCKS_PER_SEC;
    return elapsed_seconds / (double)repetitions;
}
