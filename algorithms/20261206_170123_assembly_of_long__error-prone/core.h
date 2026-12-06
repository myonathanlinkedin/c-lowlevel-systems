#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#pragma once
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

Graph *graph_create(uint8_t k);
void graph_destroy(Graph *g);
bool graph_add_read(Graph *g, const char *read);
void graph_simplify(Graph *g);
char **graph_assemble(Graph *g, size_t *contig_count);
void free_contigs(char **contigs, size_t count);

#ifdef __cplusplus
}
#endif
