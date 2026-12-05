#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#include "core.h"
#include <stdlib.h>
#include <assert.h>

/* Helper: check if a number is a power of two */
static inline bool is_power_of_two(size_t x) {
    return x != 0 && (x & (x - 1)) == 0;
}

bool pipeline_init(pipeline_t *p, size_t capacity) {
    if (!p || capacity < 2 || !is_power_of_two(capacity)) {
        return false;
    }
    p->buffer = (void **)malloc(sizeof(void *) * capacity);
    if (!p->buffer) {
        return false;
    }
    p->capacity = capacity;
    p->mask = capacity - 1;
    atomic_store_explicit(&p->head, 0, memory_order_relaxed);
    atomic_store_explicit(&p->tail, 0, memory_order_relaxed);
    return true;
}

void pipeline_destroy(pipeline_t *p) {
    if (!p) return;
    free(p->buffer);
    p->buffer = NULL;
    p->capacity = 0;
    p->mask = 0;
    atomic_store_explicit(&p->head, 0, memory_order_relaxed);
    atomic_store_explicit(&p->tail, 0, memory_order_relaxed);
}

/* Single‑producer, single‑consumer lock‑free push */
bool pipeline_push(pipeline_t *p, void *item) {
    size_t tail = atomic_load_explicit(&p->tail, memory_order_relaxed);
    size_t next_tail = (tail + 1) & p->mask;
    size_t head = atomic_load_explicit(&p->head, memory_order_acquire);
    if (next_tail == head) {
        /* Full */
        return false;
    }
    p->buffer[tail] = item;
    atomic_store_explicit(&p->tail, next_tail, memory_order_release);
    return true;
}

/* Single‑producer, single‑consumer lock‑free pop */
bool pipeline_pop(pipeline_t *p, void **item) {
    size_t head = atomic_load_explicit(&p->head, memory_order_relaxed);
    size_t tail = atomic_load_explicit(&p->tail, memory_order_acquire);
    if (head == tail) {
        /* Empty */
        return false;
    }
    *item = p->buffer[head];
    size_t next_head = (head + 1) & p->mask;
    atomic_store_explicit(&p->head, next_head, memory_order_release);
    return true;
}
