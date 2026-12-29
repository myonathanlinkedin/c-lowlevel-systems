#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>

#include "types.h"
#include <stdio.h>
#include <assert.h>

int main(void) {
    rrr_global_t smr;
    rrr_init(&smr);

    lf_stack_t stack;
    lf_stack_init(&stack);

    /* Test 1: Push and pop a single element */
    assert(lf_stack_push(&smr, &stack, 42));
    int val = 0;
    assert(lf_stack_pop(&smr, &stack, &val));
    assert(val == 42);
    assert(!lf_stack_pop(&smr, &stack, &val));   /* Stack should be empty */

    /* Test 2: Push multiple elements and verify LIFO order */
    const int N = 1000;
    for (int i = 0; i < N; ++i) {
        assert(lf_stack_push(&smr, &stack, i));
    }
    for (int i = N - 1; i >= 0; --i) {
        assert(lf_stack_pop(&smr, &stack, &val));
        assert(val == i);
    }
    assert(!lf_stack_pop(&smr, &stack, &val));

    /* Test 3: Stress test – interleaved push/pop */
    for (int i = 0; i < 5000; ++i) {
        assert(lf_stack_push(&smr, &stack, i));
        if (i % 3 == 0) {
            assert(lf_stack_pop(&smr, &stack, &val));
            assert(val == i);
        }
    }
    /* Drain remaining items */
    int count = 0;
    while (lf_stack_pop(&smr, &stack, &val)) {
        (void)val;
        ++count;
    }
    assert(count == 5000 - (5000 / 3));

    /* Clean up */
    lf_stack_destroy(&smr, &stack);
    rrr_free_all(&smr);

    printf("All RRR‑SMR lock‑free stack tests passed.\n");
    return 0;
}
