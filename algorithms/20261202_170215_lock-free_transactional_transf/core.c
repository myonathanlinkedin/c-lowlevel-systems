#include "types.h"
#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>

#include "core.h"
#include <stdlib.h>
#include <assert.h>

// Initialize an empty list
void list_init(List *list) {
    atomic_store(&list->head, NULL);
}

// Create a new node
Node *node_create(int value) {
    Node *n = (Node *)malloc(sizeof(Node));
    if (!n) return NULL;
    n->value = value;
    atomic_store(&n->next, NULL);
    return n;
}

// Free a node (does not free its successors)
void node_free(Node *node) {
    free(node);
}

// Insert new_node after pred (pred may be NULL for head insertion)
bool list_insert_after(Node *pred, Node *new_node) {
    if (!new_node) return false;
    Node *old_next;
    if (pred) {
        old_next = atomic_load(&pred->next);
        atomic_store(&new_node->next, old_next);
        // CAS pred->next from old_next to new_node
        return atomic_compare_exchange_strong(&pred->next, &old_next, new_node);
    } else {
        // Insertion at head is not allowed via this function
        return false;
    }
}

// Remove node after pred, returning it via *removed
bool list_remove_after(Node *pred, Node **removed) {
    if (!pred || !removed) return false;
    Node *old_next = atomic_load(&pred->next);
    if (!old_next) return false; // nothing to remove
    Node *next_next = atomic_load(&old_next->next);
    // Attempt to swing pred->next to next_next
    if (atomic_compare_exchange_strong(&pred->next, &old_next, next_next)) {
        *removed = old_next;
        return true;
    }
    return false;
}

// Push node to front of list
bool list_push_front(List *list, Node *new_node) {
    if (!list || !new_node) return false;
    Node *old_head;
    do {
        old_head = atomic_load(&list->head);
        atomic_store(&new_node->next, old_head);
    } while (!atomic_compare_exchange_weak(&list->head, &old_head, new_node));
    return true;
}

// Pop node from front of list
bool list_pop_front(List *list, Node **removed) {
    if (!list || !removed) return false;
    Node *old_head;
    Node *next;
    do {
        old_head = atomic_load(&list->head);
        if (!old_head) return false; // empty
        next = atomic_load(&old_head->next);
    } while (!atomic_compare_exchange_weak(&list->head, &old_head, next));
    *removed = old_head;
    return true;
}

// Transactional transformation: atomically replace pred->next from expected to desired
bool list_txn_transform(List *list, TxnDesc *txn) {
    if (!list || !txn) return false;
    // If pred is NULL, we operate on the list head
    if (txn->pred == NULL) {
        Node *old_head = atomic_load(&list->head);
        if (old_head != txn->expected) return false;
        return atomic_compare_exchange_strong(&list->head, &txn->expected, txn->desired);
    } else {
        Node *curr = atomic_load(&txn->pred->next);
        if (curr != txn->expected) return false;
        return atomic_compare_exchange_strong(&txn->pred->next, &txn->expected, txn->desired);
    }
}
