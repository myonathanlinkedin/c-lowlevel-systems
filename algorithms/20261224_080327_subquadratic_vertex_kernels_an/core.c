#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>

#include "core.h"
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>

static void ensure_adj_capacity(Graph *g, int v, int needed) {
    if (g->adj_cap[v] >= needed) return;
    int new_cap = g->adj_cap[v] ? g->adj_cap[v] * 2 : 4;
    while (new_cap < needed) new_cap *= 2;
    int *new_arr = (int*)realloc(g->adj[v], new_cap * sizeof(int));
    assert(new_arr);
    g->adj[v] = new_arr;
    g->adj_cap[v] = new_cap;
}

static bool edge_exists(Graph *g, int u, int v) {
    for (int i = 0; i < g->adj_len[u]; ++i)
        if (g->adj[u][i] == v) return true;
    return false;
}

static void add_edge_nocheck(Graph *g, int u, int v) {
    ensure_adj_capacity(g, u, g->adj_len[u] + 1);
    g->adj[u][g->adj_len[u]++] = v;
    ensure_adj_capacity(g, v, g->adj_len[v] + 1);
    g->adj[v][g->adj_len[v]++] = u;
}

Graph* graph_create(int n) {
    assert(n >= 0);
    Graph *g = (Graph*)malloc(sizeof(Graph));
    assert(g);
    g->n = n;
    g->adj = (int**)calloc(n, sizeof(int*));
    g->adj_len = (int*)calloc(n, sizeof(int));
    g->adj_cap = (int*)calloc(n, sizeof(int));
    g->alive = (bool*)calloc(n, sizeof(bool));
    for (int i = 0; i < n; ++i) g->alive[i] = true;
    return g;
}

void graph_add_edge(Graph *g, int u, int v) {
    assert(g && u >= 0 && u < g->n && v >= 0 && v < g->n);
    assert(g->alive[u] && g->alive[v]);
    if (u == v) return;                 // ignore self‑loops
    if (edge_exists(g, u, v)) return;   // ignore parallel edges
    add_edge_nocheck(g, u, v);
}

static void remove_edge(Graph *g, int u, int v) {
    // remove v from u's list
    for (int i = 0; i < g->adj_len[u]; ++i) {
        if (g->adj[u][i] == v) {
            g->adj[u][i] = g->adj[u][--g->adj_len[u]];
            break;
        }
    }
    // remove u from v's list
    for (int i = 0; i < g->adj_len[v]; ++i) {
        if (g->adj[v][i] == u) {
            g->adj[v][i] = g->adj[v][--g->adj_len[v]];
            break;
        }
    }
}

static void delete_vertex(Graph *g, int v) {
    assert(g->alive[v]);
    // remove all incident edges
    while (g->adj_len[v] > 0) {
        int nb = g->adj[v][g->adj_len[v] - 1];
        remove_edge(g, v, nb);
    }
    g->alive[v] = false;
}

// Kernelization core
int kernel_fvs(Graph *g, int k, int **forced_vertices, int *forced_count) {
    assert(g && forced_vertices && forced_count);
    *forced_vertices = NULL;
    *forced_count = 0;
    int capacity = 0;

    bool changed = true;
    while (changed) {
        changed = false;
        for (int v = 0; v < g->n; ++v) {
            if (!g->alive[v]) continue;
            int deg = g->adj_len[v];
            if (deg == 0) {
                delete_vertex(g, v);
                changed = true;
            } else if (deg == 1) {
                // leaf can be safely removed
                delete_vertex(g, v);
                changed = true;
            } else if (deg == 2) {
                int a = g->adj[v][0];
                int b = g->adj[v][1];
                delete_vertex(g, v);
                if (a != b && !edge_exists(g, a, b))
                    add_edge_nocheck(g, a, b);
                changed = true;
            } else if (deg > k) {
                // high‑degree rule: v must belong to any FVS of size ≤ k
                if (*forced_count >= capacity) {
                    capacity = capacity ? capacity * 2 : 4;
                    *forced_vertices = (int*)realloc(*forced_vertices, capacity * sizeof(int));
                    assert(*forced_vertices);
                }
                (*forced_vertices)[(*forced_count)++] = v;
                delete_vertex(g, v);
                k--;                     // we spent one budget unit
                if (k < 0) return -1;    // impossible
                changed = true;
                break; // restart scan because k changed
            }
        }
    }

    // Final size bound check (optional sanity)
    int alive_cnt = 0;
    for (int i = 0; i < g->n; ++i) if (g->alive[i]) ++alive_cnt;
    assert(alive_cnt <= k * k + k); // classic O(k^2) bound
    return k;
}

void graph_free(Graph *g) {
    if (!g) return;
    for (int i = 0; i < g->n; ++i) free(g->adj[i]);
    free(g->adj);
    free(g->adj_len);
    free(g->adj_cap);
    free(g->alive);
    free(g);
}
