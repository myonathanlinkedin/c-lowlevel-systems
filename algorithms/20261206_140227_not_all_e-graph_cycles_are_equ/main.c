#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>

#include "types.h"
#include "core.h"
#include <stdio.h>
#include <assert.h>

static void test1() {
    Graph *g = graph_create(3);
    graph_add_edge(g, 0, 1);
    graph_add_edge(g, 1, 2);
    graph_add_edge(g, 2, 0);
    Cycle *cycles;
    int num;
    find_removable_cycles(g, &cycles, &num);
    assert(num == 1);
    assert(cycles[0].len == 3);
    int expected[3] = {0,1,2};
    for (int i = 0; i < 3; ++i) {
        assert(cycles[0].nodes[i] == expected[i]);
    }
    for (int i = 0; i < num; ++i) free(cycles[i].nodes);
    free(cycles);
    graph_free(g);
}

static void test2() {
    Graph *g = graph_create(4);
    graph_add_edge(g, 0, 1);
    graph_add_edge(g, 1, 2);
    graph_add_edge(g, 2, 0);
    graph_add_edge(g, 2, 3);
    Cycle *cycles;
    int num;
    find_removable_cycles(g, &cycles, &num);
    assert(num == 0);
    free(cycles);
    graph_free(g);
}

static void test3() {
    Graph *g = graph_create(6);
    graph_add_edge(g, 0, 1);
    graph_add_edge(g, 1, 2);
    graph_add_edge(g, 2, 0);
    graph_add_edge(g, 3, 4);
    graph_add_edge(g, 4, 5);
    graph_add_edge(g, 5, 3);
    Cycle *cycles;
    int num;
    find_removable_cycles(g, &cycles, &num);
    assert(num == 2);
    for (int i = 0; i < num; ++i) free(cycles[i].nodes);
    free(cycles);
    graph_free(g);
}

static void test4() {
    Graph *g = graph_create(5);
    graph_add_edge(g, 0, 1);
    graph_add_edge(g, 1, 2);
    graph_add_edge(g, 2, 0);
    graph_add_edge(g, 2, 3);
    graph_add_edge(g, 3, 4);
    graph_add_edge(g, 4, 2);
    Cycle *cycles;
    int num;
    find_removable_cycles(g, &cycles, &num);
    assert(num == 0);
    free(cycles);
    graph_free(g);
}

int main() {
    test1();
    test2();
    test3();
    test4();
    printf("All tests passed.\n");
    return 0;
}
