#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>

#pragma once
#include "types.h"

Graph* graph_create(int n);
void graph_add_edge(Graph *g, int u, int v);
void graph_free(Graph *g);

int find_removable_cycles(Graph *g, Cycle **cycles_out, int *num_cycles_out);
