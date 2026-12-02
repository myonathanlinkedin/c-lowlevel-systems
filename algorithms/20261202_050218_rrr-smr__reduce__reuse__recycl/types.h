#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#pragma once
#include <stdatomic.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct lf_node {
    int value;
    struct lf_node* next;
} lf_node;

typedef struct lf_stack {
    _Atomic(lf_node*) head;
} lf_stack;

typedef struct retired_node {
    lf_node* node;
    uint64_t epoch;
    struct retired_node* next;
} retired_node;

typedef struct thread_data {
    uint64_t local_epoch;
    retired_node* retired;
    size_t retired_count;
    size_t op_count;
} thread_data;
