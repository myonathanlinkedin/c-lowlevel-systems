#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdint.h>

#pragma once
#include "types.h"

Tree* tree_create(size_t n);
void tree_add_edge(Tree* t, size_t u, size_t v);
void tree_free(Tree* t);

/* 
 * Returns a newly allocated array containing all vertex indices whose
 * graph distance from `src` lies in the inclusive range [low, high].
 * The array is sorted in ascending order.
 * The caller receives the number of elements via `out_count`.
 * If no vertex satisfies the condition, *out_count is set to 0 and NULL is returned.
 */
size_t* tree_nodes_in_distance_range(const Tree* t,
                                     size_t src,
                                     size_t low,
                                     size_t high,
                                     size_t* out_count);
