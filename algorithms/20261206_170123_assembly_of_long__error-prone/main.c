#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "types.h"
#include "core.h"
#include <assert.h>
#include <stdio.h>

static void test_simple_linear(void)
{
    Graph *g = graph_create(3);
    assert(g);
    assert(graph_add_read(g, "AAACCCGGGTTT"));
    graph_simplify(g);
    size_t cnt = 0;
    char **contigs = graph_assemble(g, &cnt);
    assert(cnt == 1);
    assert(strcmp(contigs[0], "AAACCCGGGTTT") == 0);
    free_contigs(contigs, cnt);
    graph_destroy(g);
}

static void test_branching(void)
{
    Graph *g = graph_create(3);
    assert(g);
    /* Reads forming a Y‑shaped graph:
       AAA -> AAB, AAC */
    assert(graph_add_read(g, "AAAB"));
    assert(graph_add_read(g, "AAAC"));
    graph_simplify(g);
    size_t cnt = 0;
    char **contigs = graph_assemble(g, &cnt);
    /* Expected contigs: "AAAB" and "AAAC" */
    assert(cnt == 2);
    bool ok1 = strcmp(contigs[0], "AAAB") == 0 || strcmp(contigs[1], "AAAB") == 0;
    bool ok2 = strcmp(contigs[0], "AAAC") == 0 || strcmp(contigs[1], "AAAC") == 0;
    assert(ok1 && ok2);
    free_contigs(contigs, cnt);
    graph_destroy(g);
}

static void test_cycle(void)
{
    Graph *g = graph_create(3);
    assert(g);
    /* Circular genome: ATGATG */
    assert(graph_add_read(g, "ATGAT"));
    assert(graph_add_read(g, "TGATG"));
    graph_simplify(g);
    size_t cnt = 0;
    char **contigs = graph_assemble(g, &cnt);
    assert(cnt == 1);
    /* The assembler may output any rotation; check length */
    assert(strlen(contigs[0]) == 6);
    free_contigs(contigs, cnt);
    graph_destroy(g);
}

int main(void)
{
    test_simple_linear();
    test_branching();
    test_cycle();
    printf("All tests passed.\n");
    return 0;
}
