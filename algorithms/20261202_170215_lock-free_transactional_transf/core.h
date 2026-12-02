#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdbool.h>

#pragma once
#include "types.h"

// List management
void list_init(List *list);
bool list_insert_after(Node *pred, Node *new_node);
bool list_remove_after(Node *pred, Node **removed);
bool list_push_front(List *list, Node *new_node);
bool list_pop_front(List *list, Node **removed);

// Transactional transformation
bool list_txn_transform(List *list, TxnDesc *txn);

// Utility
Node *node_create(int value);
void node_free(Node *node);
