#include "types.h"
#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>

#include "core.h"
#include <stdio.h>
#include <assert.h>

static void test_basic_operations(void) {
    List lst;
    list_init(&lst);

    // Create nodes
    Node *n1 = node_create(1);
    Node *n2 = node_create(2);
    Node *n3 = node_create(3);
    assert(n1 && n2 && n3);

    // Push front: 3 -> 2 -> 1
    assert(list_push_front(&lst, n3));
    assert(list_push_front(&lst, n2));
    assert(list_push_front(&lst, n1));

    // Verify order via traversal
    Node *cur = atomic_load(&lst.head);
    assert(cur == n1 && cur->value == 1);
    cur = atomic_load(&cur->next);
    assert(cur == n2 && cur->value == 2);
    cur = atomic_load(&cur->next);
    assert(cur == n3 && cur->value == 3);
    assert(atomic_load(&cur->next) == NULL);

    // Remove middle node (n2)
    Node *removed = NULL;
    assert(list_remove_after(n1, &removed));
    assert(removed == n2);
    node_free(removed);

    // List should be 1 -> 3
    cur = atomic_load(&lst.head);
    assert(cur == n1);
    cur = atomic_load(&cur->next);
    assert(cur == n3);
    assert(atomic_load(&cur->next) == NULL);

    // Pop front (n1)
    assert(list_pop_front(&lst, &removed));
    assert(removed == n1);
    node_free(removed);

    // Remaining head should be n3
    cur = atomic_load(&lst.head);
    assert(cur == n3);
    assert(atomic_load(&cur->next) == NULL);

    // Clean up
    assert(list_pop_front(&lst, &removed));
    assert(removed == n3);
    node_free(removed);
    assert(atomic_load(&lst.head) == NULL);
}

static void test_transactional_transform(void) {
    List lst;
    list_init(&lst);

    // Build list: A -> B -> C
    Node *A = node_create(10);
    Node *B = node_create(20);
    Node *C = node_create(30);
    assert(A && B && C);
    assert(list_push_front(&lst, C));
    assert(list_push_front(&lst, B));
    assert(list_push_front(&lst, A));

    // Verify initial layout
    Node *cur = atomic_load(&lst.head);
    assert(cur == A);
    assert(atomic_load(&A->next) == B);
    assert(atomic_load(&B->next) == C);
    assert(atomic_load(&C->next) == NULL);

    // Transaction: replace B->next (C) with a new node D
    Node *D = node_create(40);
    assert(D);
    TxnDesc txn = {
        .pred = B,
        .expected = C,
        .desired = D
    };
    assert(list_txn_transform(&lst, &txn));

    // Verify transformation
    assert(atomic_load(&B->next) == D);
    assert(atomic_load(&D->next) == NULL);
    assert(atomic_load(&C->next) == NULL); // C is now detached

    // Cleanup: remove D and reattach C via another transaction
    TxnDesc txn2 = {
        .pred = B,
        .expected = D,
        .desired = C
    };
    assert(list_txn_transform(&lst, &txn2));
    assert(atomic_load(&B->next) == C);
    node_free(D);

    // Final list should be A -> B -> C
    cur = atomic_load(&lst.head);
    assert(cur == A);
    assert(atomic_load(&A->next) == B);
    assert(atomic_load(&B->next) == C);
    assert(atomic_load(&C->next) == NULL);

    // Clean up all nodes
    Node *tmp;
    while (list_pop_front(&lst, &tmp)) {
        node_free(tmp);
    }
    assert(atomic_load(&lst.head) == NULL);
}

int main(void) {
    test_basic_operations();
    test_transactional_transform();
    printf("All lock‑free transactional list tests passed.\n");
    return 0;
}
