#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>

static void test_basic_pack_unpack(void) {
    float src[8] = {0.0f, 1.1f, 2.2f, 3.3f, 4.4f, 5.5f, 6.6f, 7.7f};
    size_t idx[4] = {7, 0, 3, 5};
    float packed[4] = {0};

    simd_pack_t pack_params = {
        .source = src,
        .indices = idx,
        .count = 4,
        .packed = packed
    };

    assert(pack_simd(&pack_params, 8) == true);
    assert(packed[0] == 7.7f);
    assert(packed[1] == 0.0f);
    assert(packed[2] == 3.3f);
    assert(packed[3] == 5.5f);

    /* Modify packed data */
    for (size_t i = 0; i < 4; ++i) {
        packed[i] *= 2.0f; /* simple SIMD‑like operation */
    }

    /* Unpack back */
    assert(unpack_simd(&pack_params, 8) == true);
    assert(src[7] == 15.4f);
    assert(src[0] == 0.0f);
    assert(src[3] == 6.6f);
    assert(src[5] == 11.0f);
}

static void test_zero_elements(void) {
    float src[3] = {1.0f, 2.0f, 3.0f};
    size_t idx[1] = {0};
    float packed[1] = {0};

    simd_pack_t p = { .source = src, .indices = idx, .count = 0, .packed = packed };
    assert(pack_simd(&p, 3) == true);
    assert(unpack_simd(&p, 3) == true);
}

static void test_out_of_bounds(void) {
    float src[5] = {0};
    size_t idx[2] = {1, 5}; /* 5 is out of bounds */
    float packed[2] = {0};

    simd_pack_t p = { .source = src, .indices = idx, .count = 2, .packed = packed };
    assert(pack_simd(&p, 5) == false);
    /* Unpack should also fail */
    assert(unpack_simd(&p, 5) == false);
}

static void test_add_packed(void) {
    float a_src[6] = {0, 1, 2, 3, 4, 5};
    float b_src[6] = {5, 4, 3, 2, 1, 0};
    size_t idx[3] = {0, 2, 5};
    float a_pack[3] = {0};
    float b_pack[3] = {0};
    float out[3] = {0};

    simd_pack_t pa = { .source = a_src, .indices = idx, .count = 3, .packed = a_pack };
    simd_pack_t pb = { .source = b_src, .indices = idx, .count = 3, .packed = b_pack };

    assert(pack_simd(&pa, 6) == true);
    assert(pack_simd(&pb, 6) == true);

    add_packed(&pa, &pb, out);
    assert(out[0] == 5.0f);   /* 0 + 5 */
    assert(out[1] == 5.0f);   /* 2 + 3 */
    assert(out[2] == 5.0f);   /* 5 + 0 */

    /* Scatter result back into a_src */
    simd_pack_t result = { .source = a_src, .indices = idx, .count = 3, .packed = out };
    assert(unpack_simd(&result, 6) == true);
    assert(a_src[0] == 5.0f);
    assert(a_src[2] == 5.0f);
    assert(a_src[5] == 5.0f);
}

int main(void) {
    test_basic_pack_unpack();
    test_zero_elements();
    test_out_of_bounds();
    test_add_packed();

    printf("All SIMD packing unit tests passed.\n");
    return EXIT_SUCCESS;
}
