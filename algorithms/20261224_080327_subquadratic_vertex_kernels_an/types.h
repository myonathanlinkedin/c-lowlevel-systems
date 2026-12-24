#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#pragma once
#include <stdbool.h>
#include <stddef.h>

typedef struct {
    int n;                 // current number of vertices (0..n-1)
    int **adj;             // adjacency lists, adj[v] points to array of neighbors
    int *adj_len;          // length of each adjacency list
    int *adj_cap;          // capacity of each adjacency list
    bool *alive;           // vertex is still present in the graph
} Graph;
