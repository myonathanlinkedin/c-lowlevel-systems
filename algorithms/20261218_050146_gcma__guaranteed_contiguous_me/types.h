#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#pragma once
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t *buffer;      // base address of the arena
    size_t   capacity;    // total size of the arena in bytes
    size_t   offset;      // current allocation offset from buffer
    size_t   alignment;   // required alignment for allocations
} GcmaArena;
