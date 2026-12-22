#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#pragma once
#include <stdatomic.h>
#include <stddef.h>
#include <stdbool.h>

typedef struct lf_node {
    int value;
    struct lf_node* next;
} lf_node_t;

typedef struct lf_stack {
    _Atomic(lf_node_t*) head;
} lf_stack_t;
