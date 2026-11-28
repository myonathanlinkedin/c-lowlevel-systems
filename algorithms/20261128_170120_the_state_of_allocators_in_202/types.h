#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>

#pragma once
#include <stddef.h>
#include <stdbool.h>
#include <stdatomic.h>

typedef struct {
    unsigned char *base;      // start of the memory pool
    size_t          capacity; // total size of the pool in bytes
    _Atomic size_t  offset;   // current bump offset (atomic for thread‑safety)
    bool            initialized;
} Allocator;
