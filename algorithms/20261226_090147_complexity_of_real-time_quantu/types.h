#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>

#pragma once
#include <stddef.h>
#include <complex.h>

typedef struct {
    size_t n;          // dimension (n x n)
    double *data;      // row-major real matrix
} Matrix;

typedef struct {
    size_t n;          // dimension (n x n)
    double complex *data; // row-major complex matrix
} CMatrix;
