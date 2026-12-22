#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>

#include "types.h"
#include "core.h"
#include <assert.h>

/* Initialize the stack with an empty head. */
void lf_stack_init(lf_stack_t* stack) {
    assert(stack != NULL);
    atomic_store_explicit(&stack->head, NULL, memory_order_relaxed);
}

/* Push a node using a lock‑free CAS loop (Treiber stack). */
void lf_stack_push(lf_stack_t* stack, lf_node_t* node) {
    assert(stack != NULL && node != NULL);
    lf_node_t* old_head;
    do {
        old_head = atomic_load_explicit(&stack->head, memory_order_acquire);
        node->next = old_head;
    } while (!atomic_compare_exchange_weak_explicit(
        &stack->head,
        &old_head,
        node,
        memory_order_release,
        memory_order_acquire));
}

/* Pop a node using a lock‑free CAS loop. */
lf_node_t* lf_stack_pop(lf_stack_t* stack) {
    assert(stack != NULL);
    lf_node_t* old_head;
    lf_node_t* next;
    do {
        old_head = atomic_load_explicit(&stack->head, memory_order_acquire);
        if (old_head == NULL) {
            return NULL;               /* Stack empty */
        }
        next = old_head->next;
    } while (!atomic_compare_exchange_weak_explicit(
        &stack->head,
        &old_head,
        next,
        memory_order_acquire,
        memory_order_acquire));
    /* Decoupled reclamation: caller must free `old_head`. */
    return old_head;
}
