#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#pragma once

#include "types.h"

/* StringPool management */
void sp_init(StringPool *sp);
void sp_free(StringPool *sp);
bool sp_add(StringPool *sp, const char *str);
void sp_clear(StringPool *sp);

/* XorShift64 PRNG */
void xs_init(XorShift64 *rng, uint64_t seed);
uint64_t xs_next(XorShift64 *rng);

/* Generate a fuzzing input from the pool */
void fuzz_generate(const StringPool *sp,
                   XorShift64 *rng,
                   char *out_buf,
                   size_t out_bufsize);
