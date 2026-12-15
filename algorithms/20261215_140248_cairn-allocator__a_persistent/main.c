#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdint.h>

#include "types.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>

int main(void) {
    cairn_init();

    /* Simple allocation test */
    void* a = cairn_alloc(100);
    assert(a != NULL);
    memset(a, 0xAA, 100);

    void* b = cairn_alloc(200);
    assert(b != NULL);
    memset(b, 0xBB, 200);

    /* Verify that allocations do not overlap */
    assert(((unsigned char*)a + 100) <= (unsigned char*)b);

    /* Free first block and allocate a smaller one – should reuse freed space */
    cairn_free(a);
    void* c = cairn_alloc(80);
    assert(c != NULL);
    assert(c == a); /* Reused the same region */

    /* Allocate a large block to force split */
    void* d = cairn_alloc(50000);
    assert(d != NULL);

    /* Free middle block and test coalescing */
    cairn_free(b);
    cairn_free(d);
    /* After freeing b and d, the arena should coalesce them into a single large free block */
    /* Allocate a block that fits into the combined space */
    void* e = cairn_alloc(60000);
    assert(e != NULL);
    assert(e == b || e == d); /* Should start at one of the previously freed blocks */

    /* Edge case: zero‑size allocation */
    void* z = cairn_alloc(0);
    assert(z == NULL);

    /* Exhaustive allocation until failure */
    size_t total = 0;
    while (cairn_alloc(4096) != NULL) {
        total += 4096;
    }
    /* Ensure we have consumed most of the arena */
    assert(total > CAIRN_ARENA_SIZE / 2);

    /* Clean up: free everything */
    cairn_free(c);
    cairn_free(e);
    /* Final dump for visual inspection (optional) */
    cairn_dump();

    printf("All Cairn‑Allocator tests passed.\n");
    return 0;
}
