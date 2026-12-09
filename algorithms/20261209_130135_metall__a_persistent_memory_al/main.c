#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>

#include "core.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static void test_basic(void) {
    const char *path = "test.pmem";
    remove(path);

    PersistentAllocator *pa = pa_init(path, 1024);
    assert(pa != NULL);

    int *x = (int*)pa_alloc(pa, sizeof(int));
    assert(x != NULL);
    *x = 12345;

    char *msg = (char*)pa_alloc(pa, 6);
    assert(msg != NULL);
    memcpy(msg, "hello", 6);

    assert(pa_sync(pa));
    pa_destroy(pa);

    /* Reopen and verify persisted data */
    pa = pa_init(path, 1024);
    assert(pa != NULL);

    /* First block header is at offset sizeof(size_t) */
    size_t first_sz;
    memcpy(&first_sz, pa->base + sizeof(size_t), sizeof(size_t));
    assert(first_sz == sizeof(int));
    int stored_int;
    memcpy(&stored_int, pa->base + sizeof(size_t) + sizeof(size_t), sizeof(int));
    assert(stored_int == 12345);

    size_t second_sz;
    memcpy(&second_sz, pa->base + sizeof(size_t) + sizeof(size_t) + first_sz + sizeof(size_t), sizeof(size_t));
    assert(second_sz == 6);
    char stored_msg[6];
    memcpy(stored_msg,
           pa->base + sizeof(size_t) + sizeof(size_t) + first_sz + sizeof(size_t) + sizeof(size_t),
           6);
    assert(memcmp(stored_msg, "hello", 6) == 0);

    pa_destroy(pa);
    remove(path);
}

static void test_edge_cases(void) {
    const char *path = "edge.pmem";
    remove(path);

    PersistentAllocator *pa = pa_init(path, 64);
    assert(pa != NULL);

    /* Zero‑size allocation must return NULL */
    assert(pa_alloc(pa, 0) == NULL);

    /* Allocate near capacity */
    void *a = pa_alloc(pa, 48);
    assert(a != NULL);
    /* Next allocation should fail */
    void *b = pa_alloc(pa, 48);
    assert(b == NULL);

    pa_destroy(pa);
    remove(path);
}

int main(void) {
    test_basic();
    test_edge_cases();
    printf("All tests passed.\n");
    return 0;
}
