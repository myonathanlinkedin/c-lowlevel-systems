#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#include "core.h"
#include "types.h"
#include <stdlib.h>
#include <stdatomic.h>

static _Atomic(uint64_t) global_epoch = ATOMIC_VAR_INIT(0);
static _Atomic(lf_node*) free_list = ATOMIC_VAR_INIT(NULL);

#define RETIRE_THRESHOLD 20
#define EPOCH_ADVANCE_OPS 100

_Thread_local thread_data* tdata = NULL;

static void smr_advance_epoch(void) {
    atomic_fetch_add_explicit(&global_epoch, 1, memory_order_relaxed);
}

static void smr_scan(void) {
    retired_node* cur = tdata->retired;
    retired_node* prev = NULL;
    uint64_t cur_epoch = atomic_load_explicit(&global_epoch, memory_order_acquire);
    while (cur) {
        if (cur_epoch - cur->epoch >= 2) {
            lf_node* node = cur->node;
            lf_node* old;
            do {
                old = atomic_load_explicit(&free_list, memory_order_acquire);
                node->next = old;
            } while (!atomic_compare_exchange_weak_explicit(&free_list, &old, node,
                    memory_order_release, memory_order_relaxed));
            retired_node* tofree = cur;
            if (prev) prev->next = cur->next;
            else tdata->retired = cur->next;
            cur = cur->next;
            free(tofree);
            tdata->retired_count--;
        } else {
            prev = cur;
            cur = cur->next;
        }
    }
}

static void smr_retire(lf_node* node) {
    retired_node* r = (retired_node*)malloc(sizeof(retired_node));
    r->node = node;
    r->epoch = atomic_load_explicit(&global_epoch, memory_order_acquire);
    r->next = tdata->retired;
    tdata->retired = r;
    tdata->retired_count++;
    if (tdata->retired_count >= RETIRE_THRESHOLD) {
        smr_scan();
    }
}

static lf_node* node_alloc(void) {
    lf_node* node;
    lf_node* old;
    do {
        old = atomic_load_explicit(&free_list, memory_order_acquire);
        if (!old) {
            node = (lf_node*)malloc(sizeof(lf_node));
            return node;
        }
        node = old;
    } while (!atomic_compare_exchange_weak_explicit(&free_list, &old, node->next,
            memory_order_release, memory_order_relaxed));
    return node;
}

void smr_init(void) {
    atomic_store_explicit(&global_epoch, 0, memory_order_relaxed);
    atomic_store_explicit(&free_list, NULL, memory_order_relaxed);
}

void smr_thread_register(void) {
    tdata = (thread_data*)malloc(sizeof(thread_data));
    tdata->local_epoch = atomic_load_explicit(&global_epoch, memory_order_acquire);
    tdata->retired = NULL;
    tdata->retired_count = 0;
    tdata->op_count = 0;
}

void smr_thread_unregister(void) {
    retired_node* cur = tdata->retired;
    while (cur) {
        retired_node* nxt = cur->next;
        free(cur->node);
        free(cur);
        cur = nxt;
    }
    free(tdata);
    tdata = NULL;
}

void lf_stack_init(lf_stack* s) {
    atomic_store_explicit(&s->head, NULL, memory_order_relaxed);
}

bool lf_stack_push(lf_stack* s, int value) {
    if (!tdata) smr_thread_register();
    lf_node* node = node_alloc();
    node->value = value;
    lf_node* old;
    do {
        old = atomic_load_explicit(&s->head, memory_order_acquire);
        node->next = old;
    } while (!atomic_compare_exchange_weak_explicit(&s->head, &old, node,
            memory_order_release, memory_order_relaxed));
    tdata->op_count++;
    if (tdata->op_count >= EPOCH_ADVANCE_OPS) {
        smr_advance_epoch();
        tdata->op_count = 0;
    }
    return true;
}

bool lf_stack_pop(lf_stack* s, int* out) {
    if (!tdata) smr_thread_register();
    lf_node* old;
    lf_node* next;
    do {
        old = atomic_load_explicit(&s->head, memory_order_acquire);
        if (!old) return false;
        next = old->next;
    } while (!atomic_compare_exchange_weak_explicit(&s->head, &old, next,
            memory_order_release, memory_order_relaxed));
    *out = old->value;
    smr_retire(old);
    tdata->op_count++;
    if (tdata->op_count >= EPOCH_ADVANCE_OPS) {
        smr_advance_epoch();
        tdata->op_count = 0;
    }
    return true;
}

void smr_cleanup(void) {
    lf_node* cur = atomic_load_explicit(&free_list, memory_order_acquire);
    while (cur) {
        lf_node* nxt = cur->next;
        free(cur);
        cur = nxt;
    }
}
