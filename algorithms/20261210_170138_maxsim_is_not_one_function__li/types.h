#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

/* Configuration for the LIRK benchmark kernel */
typedef struct {
    size_t size;          /* Number of elements in the data array */
    size_t stride;        /* Interaction stride (must be > 0) */
    size_t repetitions;  /* How many times to repeat the kernel */
} LirkConfig;

/* Result returned by the LIRK benchmark */
typedef struct {
    uint64_t checksum;    /* Simple checksum of the final data array */
    double   elapsed_sec;/* Elapsed time in seconds (optional, may be 0.0) */
} LirkResult;

/* Public API */
void lirk_run(const LirkConfig *cfg, LirkResult *res);
