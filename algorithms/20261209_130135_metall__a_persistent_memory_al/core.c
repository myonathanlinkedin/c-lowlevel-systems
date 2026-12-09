#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#include "core.h"
#include <stdlib.h>
#include <string.h>

static bool file_exists(const char *path) {
    FILE *f = fopen(path, "rb");
    if (f) { fclose(f); return true; }
    return false;
}

/* Store the current offset at the beginning of the region. */
static void store_offset(PersistentAllocator *pa) {
    memcpy(pa->base, &pa->offset, sizeof(size_t));
    pa->dirty = true;
}

/* Load the offset stored at the beginning of the region. */
static void load_offset(PersistentAllocator *pa) {
    memcpy(&pa->offset, pa->base, sizeof(size_t));
    if (pa->offset < sizeof(size_t) || pa->offset > pa->size)
        pa->offset = sizeof(size_t);
}

PersistentAllocator* pa_init(const char *path, size_t size) {
    if (size < sizeof(size_t) + sizeof(size_t)) return NULL; // need space for metadata

    PersistentAllocator *pa = (PersistentAllocator*)malloc(sizeof(*pa));
    if (!pa) return NULL;

    pa->size = size;
    pa->dirty = false;
    pa->base = (unsigned char*)malloc(size);
    if (!pa->base) { free(pa); return NULL; }

    if (file_exists(path)) {
        FILE *f = fopen(path, "rb");
        if (!f) { free(pa->base); free(pa); return NULL; }
        size_t read = fread(pa->base, 1, size, f);
        fclose(f);
        if (read == size) {
            load_offset(pa);
        } else {
            memset(pa->base, 0, size);
            pa->offset = sizeof(size_t);
        }
    } else {
        memset(pa->base, 0, size);
        pa->offset = sizeof(size_t);
    }

    pa->file = fopen(path, "r+b");
    if (!pa->file) {
        pa->file = fopen(path, "w+b");
        if (!pa->file) { free(pa->base); free(pa); return NULL; }
    }

    store_offset(pa); // ensure metadata is present
    return pa;
}

void* pa_alloc(PersistentAllocator *pa, size_t size) {
    if (!pa || size == 0) return NULL;

    size_t aligned = (size + 7) & ~(size_t)7;          // 8‑byte alignment
    size_t needed = sizeof(size_t) + aligned;        // header + payload

    if (pa->offset + needed > pa->size) return NULL; // out of space

    size_t cur = pa->offset;
    /* Store block size header */
    memcpy(pa->base + cur, &aligned, sizeof(size_t));
    void *payload = pa->base + cur + sizeof(size_t);
    pa->offset += needed;
    store_offset(pa);
    return payload;
}

bool pa_sync(PersistentAllocator *pa) {
    if (!pa || !pa->dirty) return true;
    if (fseek(pa->file, 0, SEEK_SET) != 0) return false;
    size_t written = fwrite(pa->base, 1, pa->size, pa->file);
    fflush(pa->file);
    pa->dirty = false;
    return written == pa->size;
}

void pa_destroy(PersistentAllocator *pa) {
    if (!pa) return;
    pa_sync(pa);
    if (pa->file) fclose(pa->file);
    if (pa->base) free(pa->base);
    free(pa);
}
