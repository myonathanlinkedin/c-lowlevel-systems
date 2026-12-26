#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdint.h>

#include "core.h"
#include <stdio.h>
#include <assert.h>

static void test_basic(void) {
    Tree *t = tree_create(7);
    /* Build the following tree:
            0
           / \
          1   2
         / \   \
        3   4   5
                 \
                  6
    */
    tree_add_edge(t, 0, 1);
    tree_add_edge(t, 0, 2);
    tree_add_edge(t, 1, 3);
    tree_add_edge(t, 1, 4);
    tree_add_edge(t, 2, 5);
    tree_add_edge(t, 5, 6);

    size_t count;
    size_t *res;

    /* distance 0..0 from 0 -> {0} */
    res = tree_nodes_in_distance_range(t, 0, 0, 0, &count);
    assert(count == 1 && res[0] == 0);
    free(res);

    /* distance 1..1 from 0 -> {1,2} */
    res = tree_nodes_in_distance_range(t, 0, 1, 1, &count);
    assert(count == 2);
    assert((res[0] == 1 && res[1] == 2) || (res[0] == 2 && res[1] == 1));
    free(res);

    /* distance 2..2 from 0 -> {3,4,5} */
    res = tree_nodes_in_distance_range(t, 0, 2, 2, &count);
    assert(count == 3 && res[0] == 3 && res[1] == 4 && res[2] == 5);
    free(res);

    /* distance 1..2 from 1 -> {0,2,3,4} */
    res = tree_nodes_in_distance_range(t, 1, 1, 2, &count);
    assert(count == 4);
    assert(res[0] == 0 && res[1] == 2 && res[2] == 3 && res[3] == 4);
    free(res);

    /* distance 3..3 from 0 -> {6} */
    res = tree_nodes_in_distance_range(t, 0, 3, 3, &count);
    assert(count == 1 && res[0] == 6);
    free(res);

    /* low > high yields empty result */
    res = tree_nodes_in_distance_range(t, 0, 5, 4, &count);
    assert(res == NULL && count == 0);

    /* high larger than tree depth returns all vertices */
    res = tree_nodes_in_distance_range(t, 0, 0, 10, &count);
    assert(count == 7);
    free(res);

    tree_free(t);
}

static void test_edge_cases(void) {
    /* Single‑node tree */
    Tree *t = tree_create(1);
    size_t count;
    size_t *res = tree_nodes_in_distance_range(t, 0, 0, 0, &count);
    assert(count == 1 && res[0] == 0);
    free(res);
    tree_free(t);
}

int main(void) {
    test_basic();
    test_edge_cases();
    printf("All tests passed.\n");
    return 0;
}
