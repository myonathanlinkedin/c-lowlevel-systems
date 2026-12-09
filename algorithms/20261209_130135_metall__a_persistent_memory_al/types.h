#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdint.h>

#pragma once
#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>

typedef struct {
    unsigned char *base;   // memory region
    size_t size;           // total size of region
    size_t offset;         // next free offset (includes metadata)
    FILE *file;            // backing file
    bool dirty;            // needs sync
} PersistentAllocator;
