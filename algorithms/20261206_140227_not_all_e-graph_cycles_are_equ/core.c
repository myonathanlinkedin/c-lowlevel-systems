#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>

#include "core.h"
#include <stdlib.h>
#include <string.h>
#include <assert.h>

Graph* graph_create(int n) {
    Graph *g = malloc(sizeof(Graph));
    g->n = n;
    g->adj = malloc(n * sizeof(int*));
    g->adj_size = calloc(n, sizeof(int));
    g->adj_capacity = calloc(n, sizeof(int));
    for (int i = 0; i < n; ++i) {
        g->adj_capacity[i] = 4;
        g->adj[i] = malloc(g->adj_capacity[i] * sizeof(int));
    }
    return g;
}

void graph_add_edge(Graph *g, int u, int v) {
    assert(u >= 0 && u < g->n && v >= 0 && v < g->n);
    if (g->adj_size[u] == g->adj_capacity[u]) {
        g->adj_capacity[u] *= 2;
        g->adj[u] = realloc(g->adj[u], g->adj_capacity[u] * sizeof(int));
    }
    g->adj[u][g->adj_size[u]++] = v;
    if (g->adj_size[v] == g->adj_capacity[v]) {
        g->adj_capacity[v] *= 2;
        g->adj[v] = realloc(g->adj[v], g->adj_capacity[v] * sizeof(int));
    }
    g->adj[v][g->adj_size[v]++] = u;
}

void graph_free(Graph *g) {
    for (int i = 0; i < g->n; ++i) {
        free(g->adj[i]);
    }
    free(g->adj);
    free(g->adj_size);
    free(g->adj_capacity);
    free(g);
}

static bool is_in_cycle(int node, int *cycle_nodes, int cycle_len) {
    for (int i = 0; i < cycle_len; ++i) {
        if (cycle_nodes[i] == node) return true;
    }
    return false;
}

static void dfs(int u, int parent, int start, bool *visited, int *stack, int stack_size,
                Graph *g, Cycle **cycles, int *num_cycles, int *capacity) {
    visited[u] = true;
    stack[stack_size++] = u;
    for (int i = 0; i < g->adj_size[u]; ++i) {
        int v = g->adj[u][i];
        if (v == parent) continue;
        if (!visited[v]) {
            dfs(v, u, start, visited, stack, stack_size, g, cycles, num_cycles, capacity);
        } else {
            int idx = -1;
            for (int j = 0; j < stack_size; ++j) {
                if (stack[j] == v) { idx = j; break; }
            }
            if (idx == -1) continue;
            int cycle_len = stack_size - idx;
            int *cycle_nodes = malloc(cycle_len * sizeof(int));
            memcpy(cycle_nodes, &stack[idx], cycle_len * sizeof(int));
            bool smallest = true;
            for (int k = 0; k < cycle_len; ++k) {
                if (cycle_nodes[k] < start) { smallest = false; break; }
            }
            if (!smallest) {
                free(cycle_nodes);
                continue;
            }
            bool removable = true;
            for (int k = 0; k < cycle_len && removable; ++k) {
                int node = cycle_nodes[k];
                for (int m = 0; m < g->adj_size[node]; ++m) {
                    int nb = g->adj[node][m];
                    if (!is_in_cycle(nb, cycle_nodes, cycle_len)) {
                        removable = false;
                        break;
                    }
                }
            }
            if (removable) {
                if (*num_cycles == *capacity) {
                    *capacity = (*capacity == 0) ? 4 : (*capacity * 2);
                    *cycles = realloc(*cycles, (*capacity) * sizeof(Cycle));
                }
                (*cycles)[*num_cycles].nodes = cycle_nodes;
                (*cycles)[*num_cycles].len = cycle_len;
                (*num_cycles)++;
            } else {
                free(cycle_nodes);
            }
        }
    }
    visited[u] = false;
    stack_size--;
}

int find_removable_cycles(Graph *g, Cycle **cycles_out, int *num_cycles_out) {
    bool *visited = calloc(g->n, sizeof(bool));
    int *stack = malloc(g->n * sizeof(int));
    Cycle *cycles = NULL;
    int capacity = 0;
    int num_cycles = 0;
    for (int s = 0; s < g->n; ++s) {
        dfs(s, -1, s, visited, stack, 0, g, &cycles, &num_cycles, &capacity);
    }
    free(visited);
    free(stack);
    *cycles_out = cycles;
    *num_cycles_out = num_cycles;
    return 0;
}
