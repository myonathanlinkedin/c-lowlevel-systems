#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include "core.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void test_triangle(void) {
    Graph *g = graph_create(3);
    graph_add_edge(g, 0, 1);
    graph_add_edge(g, 1, 2);
    graph_add_edge(g, 2, 0);
    int k = 1;
    int *forced = NULL;
    int forced_cnt = 0;
    int k_rem = kernel_fvs(g, k, &forced, &forced_cnt);
    // No vertex has degree >1, so nothing forced
    assert(k_rem == k);
    assert(forced_cnt == 0);
    // Kernel should still contain 3 vertices (no reductions apply)
    int alive = 0;
    for (int i = 0; i < g->n; ++i) if (g->alive[i]) ++alive;
    assert(alive == 3);
    free(forced);
    graph_free(g);
}

static void test_star(void) {
    // Center 0 connected to 1..5
    Graph *g = graph_create(6);
    for (int i = 1; i <= 5; ++i) graph_add_edge(g, 0, i);
    int k = 2;
    int *forced = NULL;
    int forced_cnt = 0;
    int k_rem = kernel_fvs(g, k, &forced, &forced_cnt);
    // Center degree 5 > k, must be forced
    assert(forced_cnt == 1);
    assert(forced[0] == 0);
    // Budget reduced by one
    assert(k_rem == 1);
    // Remaining vertices are isolated leaves and should be removed
    int alive = 0;
    for (int i = 0; i < g->n; ++i) if (g->alive[i]) ++alive;
    assert(alive == 0);
    free(forced);
    graph_free(g);
}

static void test_path(void) {
    // Path 0-1-2-3-4
    Graph *g = graph_create(5);
    graph_add_edge(g, 0, 1);
    graph_add_edge(g, 1, 2);
    graph_add_edge(g, 2, 3);
    graph_add_edge(g, 3, 4);
    int k = 2;
    int *forced = NULL;
    int forced_cnt = 0;
    int k_rem = kernel_fvs(g, k, &forced, &forced_cnt);
    // No high‑degree vertices, so nothing forced
    assert(forced_cnt == 0);
    // Kernel should be empty after leaf reductions
    int alive = 0;
    for (int i = 0; i < g->n; ++i) if (g->alive[i]) ++alive;
    assert(alive == 0);
    free(forced);
    graph_free(g);
}

static void test_complex(void) {
    // Graph: two triangles sharing a vertex (0)
    // 0-1-2-0 and 0-3-4-0, plus an extra leaf 5 attached to 2
    Graph *g = graph_create(6);
    graph_add_edge(g, 0, 1);
    graph_add_edge(g, 1, 2);
    graph_add_edge(g, 2, 0);
    graph_add_edge(g, 0, 3);
    graph_add_edge(g, 3, 4);
    graph_add_edge(g, 4, 0);
    graph_add_edge(g, 2, 5);
    int k = 2;
    int *forced = NULL;
    int forced_cnt = 0;
    int k_rem = kernel_fvs(g, k, &forced, &forced_cnt);
    // No vertex exceeds degree 3 > k, so none forced
    assert(forced_cnt == 0);
    // After reductions, degree‑2 vertices (1,3,4,5) are eliminated,
    // leaving a single vertex 0 with a self‑loop removed => empty kernel
    int alive = 0;
    for (int i = 0; i < g->n; ++i) if (g->alive[i]) ++alive;
    assert(alive == 0);
    free(forced);
    graph_free(g);
}

int main(void) {
    test_triangle();
    test_star();
    test_path();
    test_complex();
    printf("All tests passed.\n");
    return 0;
}
