#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#pragma once
#include <stdatomic.h>
#include <stddef.h>

typedef struct lf_node {
    struct lf_node* next;
    int value;
} lf_node_t;

typedef struct lf_stack {
    _Atomic(lf_node_t*) head;
} lf_stack_t;

typedef void (*reclaim_fn_t)(lf_node_t*);

void lf_stack_init(lf_stack_t* stack);
void lf_stack_push(lf_stack_t* stack, lf_node_t* node);
lf_node_t* lf_stack_pop(lf_stack_t* stack);
void lf_stack_pop_and_reclaim(lf_stack_t* stack, reclaim_fn_t reclaim);
