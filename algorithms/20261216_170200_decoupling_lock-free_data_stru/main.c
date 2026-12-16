#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include "core.h"
#include "types.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

static void reclaim_node(lf_node_t* node) {
    free(node);
}

static void test_basic_lifo(void) {
    lf_stack_t stack;
    lf_stack_init(&stack);
    const int N = 1000;
    for (int i = 0; i < N; ++i) {
        lf_node_t* n = (lf_node_t*)malloc(sizeof(lf_node_t));
        assert(n != NULL);
        n->value = i;
        lf_stack_push(&stack, n);
    }
    for (int i = N - 1; i >= 0; --i) {
        lf_node_t* n = lf_stack_pop(&stack);
        assert(n != NULL);
        assert(n->value == i);
        reclaim_node(n);
    }
    assert(lf_stack_pop(&stack) == NULL);
}

static void test_pop_and_reclaim(void) {
    lf_stack_t stack;
    lf_stack_init(&stack);
    lf_node_t* n = (lf_node_t*)malloc(sizeof(lf_node_t));
    assert(n != NULL);
    n->value = 42;
    lf_stack_push(&stack, n);
    lf_stack_pop_and_reclaim(&stack, reclaim_node);
    assert(lf_stack_pop(&stack) == NULL);
}

int main(void) {
    test_basic_lifo();
    test_pop_and_reclaim();
    printf("All tests passed.\n");
    return 0;
}
