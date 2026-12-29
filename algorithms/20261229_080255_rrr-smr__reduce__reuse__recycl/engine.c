#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#include "types.h"
#include <stdlib.h>
#include <assert.h>

/*--------------------------------------------------------------
 * Helper macros
 *--------------------------------------------------------------*/
#define EPOCH_INCREMENT 2U   /* Epochs advance by 2 to keep even numbers */

/*--------------------------------------------------------------
 * RRR SMR implementation
 *--------------------------------------------------------------*/

void rrr_init(rrr_global_t *g) {
    assert(g != NULL);
    atomic_store_explicit(&g->epoch, 0, memory_order_relaxed);
    atomic_store_explicit(&g->free_list, NULL, memory_order_relaxed);
    g->thread_state.local_epoch = 0;
    g->thread_state.retired_head = NULL;
    g->thread_state.retired_count = 0;
}

/* Enter a lock‑free critical section.
   Record the current global epoch so that nodes retired later
   can be safely reclaimed after the epoch advances. */
void rrr_enter_critical(rrr_global_t *g) {
    assert(g != NULL);
    uint64_t cur = atomic_load_explicit(&g->epoch, memory_order_acquire);
    g->thread_state.local_epoch = cur;
}

/* Exit a critical section.
   Attempt to advance the global epoch if enough retired nodes
   have accumulated, then reclaim any nodes whose retire epoch
   is older than the minimum observed epoch. */
void rrr_exit_critical(rrr_global_t *g) {
    assert(g != NULL);
    /* Simple heuristic: advance epoch every 40 retired nodes */
    const size_t RECLAIM_THRESHOLD = 40;
    if (g->thread_state.retired_count >= RECLAIM_THRESHOLD) {
        uint64_t new_epoch = atomic_fetch_add_explicit(&g->epoch,
                                                      EPOCH_INCREMENT,
                                                      memory_order_acq_rel) + EPOCH_INCREMENT;
        (void)new_epoch; /* In single‑threaded demo we ignore other threads */
        /* Reclaim nodes whose retire epoch is older than the current epoch */
        retired_node_t **cur = &g->thread_state.retired_head;
        while (*cur != NULL) {
            retired_node_t *node = *cur;
            if (node->retire_epoch + EPOCH_INCREMENT <= atomic_load_explicit(&g->epoch, memory_order_acquire)) {
                /* Safe to recycle */
                *cur = node->next;
                /* Push onto free list */
                lf_node_t *reclaim = node->node;
                lf_node_t *old_head;
                do {
                    old_head = atomic_load_explicit(&g->free_list, memory_order_acquire);
                    reclaim->next = old_head;
                } while (!atomic_compare_exchange_weak_explicit(&g->free_list,
                                                                &old_head,
                                                                reclaim,
                                                                memory_order_release,
                                                                memory_order_relaxed));
                free(node);
                g->thread_state.retired_count--;
            } else {
                cur = &node->next;
            }
        }
    }
}

/* Retire a node: place it on the thread‑local retired list with the
   epoch observed at retirement time. */
void rrr_retire_node(rrr_global_t *g, lf_node_t *node) {
    assert(g != NULL && node != NULL);
    retired_node_t *rnode = (retired_node_t *)malloc(sizeof(retired_node_t));
    assert(rnode != NULL);
    rnode->node = node;
    rnode->retire_epoch = g->thread_state.local_epoch;
    rnode->next = g->thread_state.retired_head;
    g->thread_state.retired_head = rnode;
    g->thread_state.retired_count++;
}

/* Allocate a node either from the free list (recycle) or via malloc. */
lf_node_t *rrr_allocate_node(rrr_global_t *g, int value) {
    assert(g != NULL);
    lf_node_t *node;
    lf_node_t *old_head;
    do {
        old_head = atomic_load_explicit(&g->free_list, memory_order_acquire);
        if (old_head == NULL) {
            node = (lf_node_t *)malloc(sizeof(lf_node_t));
            assert(node != NULL);
            node->next = NULL;
            node->value = value;
            return node;
        }
        node = old_head;
    } while (!atomic_compare_exchange_weak_explicit(&g->free_list,
                                                    &old_head,
                                                    old_head->next,
                                                    memory_order_acquire,
                                                    memory_order_relaxed));
    node->value = value;
    node->next = NULL;
    return node;
}

/* Release all resources (used at program termination). */
void rrr_free_all(rrr_global_t *g) {
    assert(g != NULL);
    /* Free free list */
    lf_node_t *cur = atomic_load_explicit(&g->free_list, memory_order_acquire);
    while (cur != NULL) {
        lf_node_t *next = cur->next;
        free(cur);
        cur = next;
    }
    atomic_store_explicit(&g->free_list, NULL, memory_order_relaxed);
    /* Free retired list (should be empty if reclamation worked) */
    retired_node_t *rcur = g->thread_state.retired_head;
    while (rcur != NULL) {
        retired_node_t *next = rcur->next;
        free(rcur->node);
        free(rcur);
        rcur = next;
    }
    g->thread_state.retired_head = NULL;
    g->thread_state.retired_count = 0;
}

/*--------------------------------------------------------------
 * Lock‑free stack implementation using the RRR SMR scheme.
 *--------------------------------------------------------------*/

void lf_stack_init(lf_stack_t *s) {
    assert(s != NULL);
    atomic_store_explicit(&s->head, NULL, memory_order_relaxed);
}

/* Push a value onto the stack. Returns true on success. */
bool lf_stack_push(rrr_global_t *g, lf_stack_t *s, int value) {
    assert(g != NULL && s != NULL);
    rrr_enter_critical(g);
    lf_node_t *new_node = rrr_allocate_node(g, value);
    lf_node_t *old_head;
    do {
        old_head = atomic_load_explicit(&s->head, memory_order_acquire);
        new_node->next = old_head;
    } while (!atomic_compare_exchange_weak_explicit(&s->head,
                                                    &old_head,
                                                    new_node,
                                                    memory_order_release,
                                                    memory_order_relaxed));
    rrr_exit_critical(g);
    return true;
}

/* Pop a value from the stack.
   Returns true and stores the value in *out_value if the stack was non‑empty.
   Returns false if the stack was empty. */
bool lf_stack_pop(rrr_global_t *g, lf_stack_t *s, int *out_value) {
    assert(g != NULL && s != NULL && out_value != NULL);
    rrr_enter_critical(g);
    lf_node_t *old_head;
    lf_node_t *next;
    do {
        old_head = atomic_load_explicit(&s->head, memory_order_acquire);
        if (old_head == NULL) {
            rrr_exit_critical(g);
            return false;   /* Empty */
        }
        next = old_head->next;
    } while (!atomic_compare_exchange_weak_explicit(&s->head,
                                                    &old_head,
                                                    next,
                                                    memory_order_acquire,
                                                    memory_order_relaxed));
    *out_value = old_head->value;
    rrr_retire_node(g, old_head);
    rrr_exit_critical(g);
    return true;
}

/* Destroy a stack: pop all remaining nodes and recycle them. */
void lf_stack_destroy(rrr_global_t *g, lf_stack_t *s) {
    assert(g != NULL && s != NULL);
    int dummy;
    while (lf_stack_pop(g, s, &dummy)) {
        /* Nodes are retired inside pop; final reclamation will happen
           when the epoch advances or at program termination. */
    }
}
