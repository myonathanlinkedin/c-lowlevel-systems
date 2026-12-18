#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>

#include "types.h"
#include "core.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_basic_operations(void) {
    StringPool sp;
    sp_init(&sp);
    assert(sp_add(&sp, "hello"));
    assert(sp_add(&sp, "world"));
    assert(sp_add(&sp, "fuzz"));
    assert(sp.count == 3);
    sp_free(&sp);
}

static void test_deterministic_fuzz(void) {
    StringPool sp;
    sp_init(&sp);
    sp_add(&sp, "alpha");
    sp_add(&sp, "beta");
    sp_add(&sp, "gamma");

    XorShift64 rng;
    xs_init(&rng, 0xDEADBEEFULL);

    char buf1[64];
    fuzz_generate(&sp, &rng, buf1, sizeof(buf1));
    assert(buf1[0] != '\0');

    /* Reset RNG – same seed must reproduce identical output */
    xs_init(&rng, 0xDEADBEEFULL);
    char buf2[64];
    fuzz_generate(&sp, &rng, buf2, sizeof(buf2));
    assert(strcmp(buf1, buf2) == 0);

    sp_free(&sp);
}

static void test_buffer_safety(void) {
    StringPool sp;
    sp_init(&sp);
    sp_add(&sp, "short");

    XorShift64 rng;
    xs_init(&rng, 12345ULL);

    char tiny[4];  /* Very small buffer */
    fuzz_generate(&sp, &rng, tiny, sizeof(tiny));
    /* Must always be NUL‑terminated */
    assert(tiny[sizeof(tiny) - 1] == '\0');

    sp_free(&sp);
}

int main(void) {
    test_basic_operations();
    test_deterministic_fuzz();
    test_buffer_safety();

    printf("All SysWeaver unit tests passed.\n");
    return 0;
}
