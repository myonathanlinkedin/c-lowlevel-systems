#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint32_t capacity;   // number of slots (must be power of two)
    uint32_t count;      // number of live entries
    // Followed in memory by capacity * 2 uint32_t values:
    // [key0, value0, key1, value1, ...]
} KVCache;

#define KV_EMPTY     0xFFFFFFFFu
#define KV_TOMBSTONE 0xFFFFFFFEu
