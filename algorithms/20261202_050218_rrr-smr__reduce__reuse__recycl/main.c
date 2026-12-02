#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include "core.h"
#include "types.h"
#include <stdio.h>
#include <assert.h>
#include <stdatomic.h>
#include <threads.h>

#define NUM_THREADS 4
#define OPS_PER_THREAD 10000

static lf_stack stack;
static atomic_int total_popped = ATOMIC_VAR_INIT(0);

int thread_func(void* arg) {
    int id = *(int*)arg;
    smr_thread_register();
    for (int i = 0; i < OPS_PER_THREAD; ++i) {
        lf_stack_push(&stack, id * OPS_PER_THREAD + i);
    }
    int value;
    for (int i = 0; i < OPS_PER_THREAD; ++i) {
        if (lf_stack_pop(&stack, &value)) {
            atomic_fetch_add_explicit(&total_popped, 1, memory_order_relaxed);
        }
    }
    smr_thread_unregister();
    return 0;
}

int main(void) {
    smr_init();
    lf_stack_init(&stack);
    /* Single‑thread correctness test */
    smr_thread_register();
    for (int i = 0; i < 1000; ++i) {
        assert(lf_stack_push(&stack, i));
    }
    for (int i = 999; i >= 0; --i) {
        int v;
        assert(lf_stack_pop(&stack, &v));
        assert(v == i);
    }
    smr_thread_unregister();
    /* Concurrent test */
    thrd_t threads[NUM_THREADS];
    int ids[NUM_THREADS];
    for (int i = 0; i < NUM_THREADS; ++i) {
        ids[i] = i;
        thrd_create(&threads[i], thread_func, &ids[i]);
    }
    for (int i = 0; i < NUM_THREADS; ++i) {
        thrd_join(threads[i], NULL);
    }
    int remaining = 0;
    int val;
    while (lf_stack_pop(&stack, &val)) {
        remaining++;
    }
    assert(remaining == 0);
    assert(atomic_load(&total_popped) == NUM_THREADS * OPS_PER_THREAD);
    smr_cleanup();
    printf("All tests passed.\n");
    return 0;
}
