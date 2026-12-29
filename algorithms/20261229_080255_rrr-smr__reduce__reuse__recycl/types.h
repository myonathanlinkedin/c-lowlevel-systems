#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>

#pragma once

#include <stddef.h>
#include <stdbool.h>
#include <stdatomic.h>
#include <stdint.h>

/*--------------------------------------------------------------
 * Core data structures for a lock‑free stack with RRR SMR.
 *--------------------------------------------------------------*/

typedef struct lf_node {
    int value;
    struct lf_node *next;
} lf_node_t;

/* Lock‑free stack head */
typedef struct lf_stack {
    _Atomic(lf_node_t *) head;
} lf_stack_t;

/* Retired node linked list (per‑thread) */
typedef struct retired_node {
    lf_node_t *node;
    uint64_t retire_epoch;
    struct retired_node *next;
} retired_node_t;

/* Per‑thread SMR state */
typedef struct rrr_thread {
    uint64_t local_epoch;               /* Epoch observed while in critical section */
    retired_node_t *retired_head;       /* List of nodes retired by this thread */
    size_t retired_count;               /* Number of nodes in retired list */
} rrr_thread_t;

/* Global SMR state */
typedef struct rrr_global {
    _Atomic(uint64_t) epoch;            /* Global epoch counter (increments by 2) */
    _Atomic(lf_node_t *) free_list;     /* Recyclable node pool (lock‑free stack) */
    /* In a real multithreaded environment we would track all thread states.
       For this single‑threaded demo we keep a single thread state. */
    rrr_thread_t thread_state;
} rrr_global_t;

/* API exported by engine.c */
void rrr_init(rrr_global_t *g);
void rrr_enter_critical(rrr_global_t *g);
void rrr_exit_critical(rrr_global_t *g);
void rrr_retire_node(rrr_global_t *g, lf_node_t *node);
lf_node_t *rrr_allocate_node(rrr_global_t *g, int value);
void rrr_free_all(rrr_global_t *g);

/* Stack API */
void lf_stack_init(lf_stack_t *s);
bool lf_stack_push(rrr_global_t *g, lf_stack_t *s, int value);
bool lf_stack_pop(rrr_global_t *g, lf_stack_t *s, int *out_value);
void lf_stack_destroy(rrr_global_t *g, lf_stack_t *s);
