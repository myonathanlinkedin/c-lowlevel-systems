#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#pragma once
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

KVCache* kvcache_create(const uint32_t *keys,
                        const uint32_t *values,
                        size_t n,
                        uint32_t capacity);
bool kvcache_get(const KVCache *cache,
                 uint32_t key,
                 uint32_t *out_value);
bool kvcache_put(KVCache *cache,
                 uint32_t key,
                 uint32_t value);
bool kvcache_delete(KVCache *cache,
                    uint32_t key);
void kvcache_destroy(KVCache *cache);

#ifdef __cplusplus
}
#endif
