
#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#pragma once
#include <stdatomic.h>
#include <stddef.h>
#include <stdbool.h>

typedef struct Node {
    int value;
    _Atomic(struct Node *) next;
} Node;

typedef struct List {
    _Atomic(Node *) head;
} List;

// Transaction descriptor for a single-pointer transformation
typedef struct TxnDesc {
    Node *pred;          // predecessor node (may be NULL for head)
    Node *expected;      // expected current next pointer of pred
    Node *desired;       // new next pointer to install
} TxnDesc;
