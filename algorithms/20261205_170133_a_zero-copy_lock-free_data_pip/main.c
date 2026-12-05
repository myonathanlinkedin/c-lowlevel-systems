#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdint.h>

#include "core.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>

/* Simple data payload for testing */
typedef struct {
    int id;
    char payload[32];
} data_t;

/* Helper to allocate a data_t on the heap */
static data_t *make_data(int id, const char *msg) {
    data_t *d = (data_t *)malloc(sizeof(data_t));
    assert(d);
    d->id = id;
    strncpy(d->payload, msg, sizeof(d->payload) - 1);
    d->payload[sizeof(d->payload) - 1] = '\0';
    return d;
}

/* Unit test: basic push/pop sequence */
static void test_basic(void) {
    pipeline_t p;
    assert(pipeline_init(&p, 8));

    data_t *d1 = make_data(1, "first");
    data_t *d2 = make_data(2, "second");

    assert(pipeline_push(&p, d1));
    assert(pipeline_push(&p, d2));

    void *out = NULL;
    assert(pipeline_pop(&p, &out));
    assert(out == d1);
    assert(((data_t *)out)->id == 1);
    free(out);

    assert(pipeline_pop(&p, &out));
    assert(out == d2);
    assert(((data_t *)out)->id == 2);
    free(out);

    /* Now empty */
    assert(!pipeline_pop(&p, &out));

    pipeline_destroy(&p);
}

/* Unit test: wrap‑around behavior */
static void test_wraparound(void) {
    pipeline_t p;
    assert(pipeline_init(&p, 4));   // capacity 4, usable slots = 3

    /* Fill to capacity-1 */
    for (int i = 0; i < 3; ++i) {
        data_t *d = make_data(i, "wrap");
        assert(pipeline_push(&p, d));
    }
    /* Next push must fail (full) */
    data_t *extra = make_data(99, "extra");
    assert(!pipeline_push(&p, extra));
    free(extra);

    /* Pop two items */
    void *out = NULL;
    for (int i = 0; i < 2; ++i) {
        assert(pipeline_pop(&p, &out));
        free(out);
    }

    /* Push two more items, causing head/tail to wrap */
    for (int i = 3; i < 5; ++i) {
        data_t *d = make_data(i, "wrap2");
        assert(pipeline_push(&p, d));
    }

    /* Drain remaining */
    while (pipeline_pop(&p, &out)) {
        free(out);
    }

    pipeline_destroy(&p);
}

/* Unit test: stress with many operations */
static void test_stress(void) {
    const size_t cap = 1024;
    pipeline_t p;
    assert(pipeline_init(&p, cap));

    const size_t ops = 100000;
    size_t pushed = 0, popped = 0;

    for (size_t i = 0; i < ops; ++i) {
        data_t *d = make_data((int)i, "stress");
        if (pipeline_push(&p, d)) {
            ++pushed;
        } else {
            free(d);  // drop when full
        }

        void *out = NULL;
        if (pipeline_pop(&p, &out)) {
            ++popped;
            free(out);
        }
    }

    /* Drain any remaining items */
    void *out = NULL;
    while (pipeline_pop(&p, &out)) {
        ++popped;
        free(out);
    }

    assert(pushed == popped);
    pipeline_destroy(&p);
}

/* Entry point */
int main(void) {
    test_basic();
    test_wraparound();
    test_stress();

    printf("All pipeline tests passed.\n");
    return 0;
}
