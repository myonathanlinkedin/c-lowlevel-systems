#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#include "core.h"
#include <stdlib.h>
#include <string.h>

/* Simple 32‑bit mix hash, deterministic */
static uint32_t hash_uint32(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}

/* Round up to next power of two (minimum 2) */
static uint32_t round_up_pow2(uint32_t v) {
    if (v < 2) return 2;
    v--;
    v |= v >> 1;
    v |= v >> 2;
    v |= v >> 4;
    v |= v >> 8;
    v |= v >> 16;
    v++;
    return v;
}

/* Access the raw entry array: each entry occupies two uint32_t slots */
static uint32_t* entry_ptr(const KVCache *c, uint32_t idx) {
    uint32_t *base = (uint32_t*)(c + 1);
    return base + (idx * 2U);
}

/* Locate slot for a key; returns index and a flag indicating if key already present */
static uint32_t find_slot(const KVCache *c, uint32_t key, bool *found) {
    uint32_t mask = c->capacity - 1U;
    uint32_t idx = hash_uint32(key) & mask;
    uint32_t first_tombstone = UINT32_MAX;
    for (;;) {
        uint32_t *e = entry_ptr(c, idx);
        uint32_t cur_key = e[0];
        if (cur_key == KV_EMPTY) {
            if (first_tombstone != UINT32_MAX) {
                *found = false;
                return first_tombstone;
            }
            *found = false;
            return idx;
        }
        if (cur_key == KV_TOMBSTONE) {
            if (first_tombstone == UINT32_MAX) first_tombstone = idx;
        } else if (cur_key == key) {
            *found = true;
            return idx;
        }
        idx = (idx + 1U) & mask;
    }
}

/* Public API ---------------------------------------------------------- */

KVCache* kvcache_create(const uint32_t *keys,
                        const uint32_t *values,
                        size_t n,
                        uint32_t capacity) {
    capacity = round_up_pow2(capacity);
    size_t bytes = sizeof(KVCache) + (size_t)capacity * 2U * sizeof(uint32_t);
    KVCache *c = (KVCache*)malloc(bytes);
    if (!c) return NULL;
    c->capacity = capacity;
    c->count = 0U;
    uint32_t *base = (uint32_t*)(c + 1);
    for (uint32_t i = 0; i < capacity * 2U; ++i) base[i] = KV_EMPTY;
    for (size_t i = 0; i < n; ++i) {
        kvcache_put(c, keys[i], values[i]);
    }
    return c;
}

bool kvcache_get(const KVCache *c, uint32_t key, uint32_t *out_value) {
    bool found;
    uint32_t idx = find_slot(c, key, &found);
    if (!found) return false;
    uint32_t *e = entry_ptr(c, idx);
    *out_value = e[1];
    return true;
}

bool kvcache_put(KVCache *c, uint32_t key, uint32_t value) {
    if (c->count >= c->capacity) return false; /* table full */
    bool found;
    uint32_t idx = find_slot(c, key, &found);
    uint32_t *e = entry_ptr(c, idx);
    if (!found) {
        e[0] = key;
        e[1] = value;
        c->count++;
        return true;
    }
    /* Overwrite existing value */
    e[1] = value;
    return true;
}

bool kvcache_delete(KVCache *c, uint32_t key) {
    bool found;
    uint32_t idx = find_slot(c, key, &found);
    if (!found) return false;
    uint32_t *e = entry_ptr(c, idx);
    e[0] = KV_TOMBSTONE;
    e[1] = 0U;
    c->count--;
    return true;
}

void kvcache_destroy(KVCache *c) {
    free(c);
}
