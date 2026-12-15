#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#include "types.h"
#include <stdio.h>
#include <string.h>

/* The persistent arena – in a real system this would be memory‑mapped file storage. */
static unsigned char cairn_arena[CAIRN_ARENA_SIZE];

/* Pointer to the first block header in the arena. */
static CairnBlockHeader* cairn_base = NULL;

/* Helper: round up `n` to the nearest multiple of CAIRN_ALIGN. */
static size_t cairn_align_up(size_t n) {
    return (n + (CAIRN_ALIGN - 1U)) & ~(CAIRN_ALIGN - 1U);
}

/* Initialise the allocator: create a single large free block covering the arena. */
void cairn_init(void) {
    cairn_base = (CairnBlockHeader*)cairn_arena;
    cairn_base->size = CAIRN_ARENA_SIZE - sizeof(CairnBlockHeader);
    cairn_base->free = true;
    cairn_base->next = NULL;
}

/* Find a suitable free block using first‑fit strategy. */
static CairnBlockHeader* cairn_find_fit(size_t aligned_size, CairnBlockHeader** prev_out) {
    CairnBlockHeader* prev = NULL;
    CairnBlockHeader* cur  = cairn_base;

    while (cur != NULL) {
        if (cur->free && cur->size >= aligned_size) {
            if (prev_out) *prev_out = prev;
            return cur;
        }
        prev = cur;
        cur = cur->next;
    }
    return NULL; /* No suitable block */
}

/* Split a free block if it is large enough to hold the requested size plus a new header. */
static void cairn_split_block(CairnBlockHeader* block, size_t aligned_size) {
    /* Minimum size for a remaining free block: header + at least 1 byte payload */
    const size_t min_remaining = sizeof(CairnBlockHeader) + CAIRN_ALIGN;

    if (block->size >= aligned_size + min_remaining) {
        unsigned char* split_ptr = (unsigned char*)block + sizeof(CairnBlockHeader) + aligned_size;
        CairnBlockHeader* new_block = (CairnBlockHeader*)split_ptr;
        new_block->size = block->size - aligned_size - sizeof(CairnBlockHeader);
        new_block->free = true;
        new_block->next = block->next;

        block->size = aligned_size;
        block->next = new_block;
    }
}

/* Allocate memory from the arena. */
void* cairn_alloc(size_t size) {
    if (size == 0U) {
        return NULL;
    }

    size_t aligned = cairn_align_up(size);
    CairnBlockHeader* prev = NULL;
    CairnBlockHeader* block = cairn_find_fit(aligned, &prev);
    if (!block) {
        return NULL; /* Out of memory */
    }

    cairn_split_block(block, aligned);
    block->free = false;

    /* Remove from free list */
    if (prev) {
        prev->next = block->next;
    } else {
        /* block is the first free block; update cairn_base's next pointer */
        /* Since cairn_base always points to the first header in the arena,
           we keep it unchanged; the free‑list is threaded through the `next`
           fields of free blocks only. */
    }

    return (void*)(block + 1);
}

/* Coalesce adjacent free blocks throughout the arena. */
static void cairn_coalesce(void) {
    CairnBlockHeader* cur = cairn_base;
    while ((unsigned char*)cur < cairn_arena + CAIRN_ARENA_SIZE) {
        unsigned char* next_addr = (unsigned char*)cur + sizeof(CairnBlockHeader) + cur->size;
        if (next_addr >= cairn_arena + CAIRN_ARENA_SIZE) {
            break; /* Reached end of arena */
        }
        CairnBlockHeader* next = (CairnBlockHeader*)next_addr;
        if (cur->free && next->free) {
            /* Merge `next` into `cur` */
            cur->size += sizeof(CairnBlockHeader) + next->size;
            cur->next = next->next;
            /* Continue without advancing `cur` to allow further merging */
        } else {
            cur = next;
        }
    }
}

/* Return a block to the allocator. */
void cairn_free(void* ptr) {
    if (!ptr) {
        return;
    }

    CairnBlockHeader* block = ((CairnBlockHeader*)ptr) - 1;
    block->free = true;

    /* Insert at head of free list */
    block->next = cairn_base->free ? cairn_base : cairn_base->next;
    cairn_base->free = true;
    cairn_base->next = block;

    cairn_coalesce();
}

/* Debug helper: dump the free‑list. */
void cairn_dump(void) {
    printf("Cairn Allocator State:\n");
    CairnBlockHeader* cur = cairn_base;
    size_t offset = 0;
    while ((unsigned char*)cur < cairn_arena + CAIRN_ARENA_SIZE) {
        printf("  Block @ offset %zu: size=%zu, free=%s\n",
               offset,
               cur->size,
               cur->free ? "yes" : "no");
        offset += sizeof(CairnBlockHeader) + cur->size;
        unsigned char* next_addr = (unsigned char*)cur + sizeof(CairnBlockHeader) + cur->size;
        if (next_addr >= cairn_arena + CAIRN_ARENA_SIZE) {
            break;
        }
        cur = (CairnBlockHeader*)next_addr;
    }
    printf("\n");
}
