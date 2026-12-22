#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include "types.h"
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <stdatomic.h>
#include <threads.h>

#define NUM_THREADS      4
#define OPS_PER_THREAD   100000

typedef struct thread_arg {
    lf_stack_t*      stack;
    atomic_int*      push_counter;
    atomic_int*      pop_counter;
} thread_arg_t;

/* Thread routine: push a batch of nodes, then pop a batch. */
static int thread_func(void* arg) {
    thread_arg_t* t = (thread_arg_t*)arg;

    /* Push phase */
    for (int i = 0; i < OPS_PER_THREAD; ++i) {
        lf_node_t* node = (lf_node_t*)malloc(sizeof(lf_node_t));
        if (!node) {
            perror("malloc");
            exit(EXIT_FAILURE);
        }
        node->value = atomic_fetch_add(t->push_counter, 1);
        lf_stack_push(t->stack, node);
    }

    /* Pop phase */
    for (int i = 0; i < OPS_PER_THREAD; ++i) {
        lf_node_t* node = lf_stack_pop(t->stack);
        if (!node) {
            break;                      /* Stack empty */
        }
        atomic_fetch_add(t->pop_counter, 1);
        free(node);                     /* Immediate reclamation for the test */
    }
    return 0;
}

/* Verify basic single‑threaded semantics. */
static void single_thread_test(void) {
    lf_stack_t stack;
    lf_stack_init(&stack);

    const int N = 10;
    lf_node_t* nodes[N];

    for (int i = 0; i < N; ++i) {
        nodes[i] = (lf_node_t*)malloc(sizeof(lf_node_t));
        nodes[i]->value = i;
        lf_stack_push(&stack, nodes[i]);
    }

    for (int i = N - 1; i >= 0; --i) {
        lf_node_t* n = lf_stack_pop(&stack);
        assert(n == nodes[i]);
        assert(n->value == i);
        free(n);
    }

    assert(lf_stack_pop(&stack) == NULL);
    printf("Single‑thread test passed.\n");
}

/* Stress test with multiple threads. */
static void multi_thread_test(void) {
    lf_stack_t stack;
    lf_stack_init(&stack);

    atomic_int push_counter = ATOMIC_VAR_INIT(0);
    atomic_int pop_counter  = ATOMIC_VAR_INIT(0);

    thrd_t threads[NUM_THREADS];
    thread_arg_t args[NUM_THREADS];

    for (int i = 0; i < NUM_THREADS; ++i) {
        args[i].stack        = &stack;
        args[i].push_counter = &push_counter;
        args[i].pop_counter  = &pop_counter;
        if (thrd_create(&threads[i], thread_func, &args[i]) != thrd_success) {
            fprintf(stderr, "Thread creation failed\n");
            exit(EXIT_FAILURE);
        }
    }

    for (int i = 0; i < NUM_THREADS; ++i) {
        thrd_join(threads[i], NULL);
    }

    int total_push = atomic_load_explicit(&push_counter, memory_order_relaxed);
    int total_pop  = atomic_load_explicit(&pop_counter,  memory_order_relaxed);

    /* Drain any remaining nodes left in the stack. */
    while (lf_stack_pop(&stack) != NULL) {
        ++total_pop;
    }

    assert(total_push == total_pop);
    printf("Multi‑thread test passed. pushes=%d pops=%d\n", total_push, total_pop);
}

/* Entry point. */
int main(void) {
    single_thread_test();
    multi_thread_test();
    return 0;
}
