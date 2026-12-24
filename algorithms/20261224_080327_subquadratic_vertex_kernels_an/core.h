#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>

#pragma once
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

// Create an empty graph with `n` vertices (0..n-1)
Graph* graph_create(int n);

// Add an undirected edge (u,v). Vertices must be alive.
void graph_add_edge(Graph *g, int u, int v);

// Free all memory associated with the graph.
void graph_free(Graph *g);

// Perform the classic O(k^2) kernelization for Feedback Vertex Set.
// `k` is the size budget. On return, `*forced_vertices` points to an
// array of vertices that must belong to any FVS of size ≤ original k.
// The caller must free this array with `free()`.
// The function returns the new value of k (budget after forced selections)
// and the graph `g` is reduced in‑place.
// The kernel size (number of alive vertices) is guaranteed ≤ k*k.
int kernel_fvs(Graph *g, int k, int **forced_vertices, int *forced_count);

#ifdef __cplusplus
}
#endif
