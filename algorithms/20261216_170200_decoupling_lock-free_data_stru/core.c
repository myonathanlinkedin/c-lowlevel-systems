#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include "types.h"
#include <assert.h>

void lf_stack_init(lf_stack_t* stack) {
    assert(stack != NULL);
    atomic_store_explicit(&stack->head, NULL, memory_order_relaxed);
}

void lf_stack_push(lf_stack_t* stack, lf_node_t* node) {
    assert(stack != NULL && node != NULL);
    lf_node_t* expected;
    do {
        expected = atomic_load_explicit(&stack->head, memory_order_acquire);
        node->next = expected;
    } while (!atomic_compare_exchange_weak_explicit(
        &stack->head,
        &expected,
        node,
        memory_order_release,
        memory_order_acquire));
}

lf_node_t* lf_stack_pop(lf_stack_t* stack) {
    assert(stack != NULL);
    lf_node_t* expected;
    lf_node_t* next;
    do {
        expected = atomic_load_explicit(&stack->head, memory_order_acquire);
        if (expected == NULL) {
            return NULL;
        }
        next = expected->next;
    } while (!atomic_compare_exchange_weak_explicit(
        &stack->head,
        &expected,
        next,
        memory_order_release,
        memory_order_acquire));
    return expected;
}

void lf_stack_pop_and_reclaim(lf_stack_t* stack, reclaim_fn_t reclaim) {
    lf_node_t* node = lf_stack_pop(stack);
    if (node != NULL && reclaim != NULL) {
        reclaim(node);
    }
}
