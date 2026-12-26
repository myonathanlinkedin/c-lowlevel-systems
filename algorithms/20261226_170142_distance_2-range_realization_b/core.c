#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#include "core.h"
#include <stdlib.h>
#include <assert.h>

/* Ensure the adjacency list has capacity for at least `needed` entries. */
static void adjlist_ensure_capacity(AdjList *list, size_t needed) {
    if (list->capacity >= needed) return;
    size_t new_cap = list->capacity ? list->capacity * 2 : 4;
    while (new_cap < needed) new_cap *= 2;
    size_t *new_buf = (size_t*)realloc(list->neighbors, new_cap * sizeof(size_t));
    assert(new_buf);
    list->neighbors = new_buf;
    list->capacity = new_cap;
}

/* Allocate an empty tree with `n` vertices (0..n-1). */
Tree* tree_create(size_t n) {
    Tree *t = (Tree*)malloc(sizeof(Tree));
    assert(t);
    t->n = n;
    t->adj = (AdjList*)calloc(n, sizeof(AdjList));
    assert(t->adj);
    return t;
}

/* Insert an undirected edge (u, v). */
void tree_add_edge(Tree* t, size_t u, size_t v) {
    assert(t);
    assert(u < t->n && v < t->n);
    AdjList *lu = &t->adj[u];
    AdjList *lv = &t->adj[v];
    adjlist_ensure_capacity(lu, lu->count + 1);
    lu->neighbors[lu->count++] = v;
    adjlist_ensure_capacity(lv, lv->count + 1);
    lv->neighbors[lv->count++] = u;
}

/* Release all memory owned by the tree. */
void tree_free(Tree* t) {
    if (!t) return;
    for (size_t i = 0; i < t->n; ++i) {
        free(t->adj[i].neighbors);
    }
    free(t->adj);
    free(t);
}

/* Breadth‑first search limited to depth `high`. */
size_t* tree_nodes_in_distance_range(const Tree* t,
                                     size_t src,
                                     size_t low,
                                     size_t high,
                                     size_t* out_count) {
    assert(t);
    assert(src < t->n);
    assert(out_count);
    *out_count = 0;
    if (low > high) return NULL;

    bool *visited = (bool*)calloc(t->n, sizeof(bool));
    assert(visited);
    size_t *queue = (size_t*)malloc(t->n * sizeof(size_t));
    assert(queue);
    size_t *dist = (size_t*)malloc(t->n * sizeof(size_t));
    assert(dist);

    size_t head = 0, tail = 0;
    queue[tail++] = src;
    visited[src] = true;
    dist[src] = 0;

    size_t result_cap = 4;
    size_t *result = (size_t*)malloc(result_cap * sizeof(size_t));
    assert(result);

    while (head < tail) {
        size_t u = queue[head++];
        size_t d = dist[u];

        if (d >= low && d <= high) {
            if (*out_count >= result_cap) {
                result_cap *= 2;
                result = (size_t*)realloc(result, result_cap * sizeof(size_t));
                assert(result);
            }
            result[(*out_count)++] = u;
        }

        if (d == high) continue;   // deeper vertices are irrelevant

        AdjList *alist = &t->adj[u];
        for (size_t i = 0; i < alist->count; ++i) {
            size_t v = alist->neighbors[i];
            if (!visited[v]) {
                visited[v] = true;
                dist[v] = d + 1;
                queue[tail++] = v;
            }
        }
    }

    free(visited);
    free(queue);
    free(dist);

    if (*out_count == 0) {
        free(result);
        return NULL;
    }

    /* Shrink to exact size. */
    result = (size_t*)realloc(result, (*out_count) * sizeof(size_t));
    assert(result);

    /* Simple insertion sort for deterministic ordering (n ≤ tree size). */
    for (size_t i = 1; i < *out_count; ++i) {
        size_t key = result[i];
        size_t j = i;
        while (j > 0 && result[j - 1] > key) {
            result[j] = result[j - 1];
            --j;
        }
        result[j] = key;
    }

    return result;
}
