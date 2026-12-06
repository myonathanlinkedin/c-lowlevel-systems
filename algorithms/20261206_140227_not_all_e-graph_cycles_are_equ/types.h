#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#pragma once
#include <stdbool.h>
#include <stddef.h>

typedef struct {
    int n;
    int **adj;
    int *adj_size;
    int *adj_capacity;
} Graph;

typedef struct {
    int *nodes;
    int len;
} Cycle;
