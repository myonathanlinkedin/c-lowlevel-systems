#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#include "core.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* ---------- StringPool implementation ---------- */
void sp_init(StringPool *sp) {
    sp->data = NULL;
    sp->count = 0;
    sp->capacity = 0;
}

static bool sp_grow(StringPool *sp) {
    size_t new_cap = sp->capacity ? sp->capacity * 2 : 4;
    char **tmp = (char **)realloc(sp->data, new_cap * sizeof(char *));
    if (!tmp) return false;
    sp->data = tmp;
    sp->capacity = new_cap;
    return true;
}

bool sp_add(StringPool *sp, const char *str) {
    if (sp->count == sp->capacity) {
        if (!sp_grow(sp)) return false;
    }
    char *copy = strdup(str);
    if (!copy) return false;
    sp->data[sp->count++] = copy;
    return true;
}

void sp_clear(StringPool *sp) {
    for (size_t i = 0; i < sp->count; ++i) {
        free(sp->data[i]);
    }
    sp->count = 0;
}

void sp_free(StringPool *sp) {
    sp_clear(sp);
    free(sp->data);
    sp->data = NULL;
    sp->capacity = 0;
}

/* ---------- XorShift64 PRNG implementation ---------- */
void xs_init(XorShift64 *rng, uint64_t seed) {
    rng->state = seed ? seed : 0x1ULL;  /* never zero */
}

uint64_t xs_next(XorShift64 *rng) {
    uint64_t x = rng->state;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    rng->state = x;
    return x;
}

/* ---------- Fuzz input generation ---------- */
static char random_mutate_char(char c, XorShift64 *rng) {
    /* With probability 1/8 flip a random bit */
    if ((xs_next(rng) & 0x7ULL) == 0ULL) {
        unsigned int bit = (unsigned int)(xs_next(rng) & 0x7U);
        c ^= (char)(1U << bit);
    }
    return c;
}

void fuzz_generate(const StringPool *sp,
                   XorShift64 *rng,
                   char *out_buf,
                   size_t out_bufsize) {
    if (out_bufsize == 0) return;
    out_buf[0] = '\0';

    if (sp->count == 0) return;

    /* Choose a random source string */
    size_t src_idx = (size_t)(xs_next(rng) % (uint64_t)sp->count);
    const char *src = sp->data[src_idx];
    size_t src_len = strlen(src);
    if (src_len == 0) return;

    /* Choose a random start within the source */
    size_t start = (size_t)(xs_next(rng) % (uint64_t)src_len);
    size_t max_len = src_len - start;
    size_t copy_len = max_len;
    if (copy_len > out_bufsize - 1) copy_len = out_bufsize - 1;

    /* Copy with optional mutation */
    for (size_t i = 0; i < copy_len; ++i) {
        out_buf[i] = random_mutate_char(src[start + i], rng);
    }
    out_buf[copy_len] = '\0';
}
