#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#pragma once

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

/* Dynamic array of nul‑terminated strings */
typedef struct {
    char   **data;      /* pointer to array of char* */
    size_t   count;     /* number of stored strings */
    size_t   capacity;  /* allocated slots */
} StringPool;

/* Simple deterministic PRNG (xorshift64) */
typedef struct {
    uint64_t state;
} XorShift64;
