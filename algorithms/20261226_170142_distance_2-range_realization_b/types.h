#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>

#pragma once
#include <stddef.h>
#include <stdbool.h>

typedef struct {
    size_t *neighbors;
    size_t count;
    size_t capacity;
} AdjList;

typedef struct {
    size_t n;          // number of vertices
    AdjList *adj;      // adjacency list array, length n
} Tree;
