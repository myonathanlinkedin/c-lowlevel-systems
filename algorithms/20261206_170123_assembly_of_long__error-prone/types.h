
#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

typedef struct Edge Edge;
typedef struct Node Node;
typedef struct Graph Graph;

struct Edge {
    Node *target;
    Edge *next;
    uint32_t count;
};

struct Node {
    uint64_t kmer;          // encoded k‑mer (2 bits per base)
    uint32_t in_deg;
    uint32_t out_deg;
    Edge *out_edges;
    Node *next;             // hash‑table chaining
    bool visited;           // for contig traversal
};

struct Graph {
    uint8_t k;              // k‑mer length (≤32)
    size_t size;            // hash table size (power of two)
    size_t n_nodes;
    Node **table;           // array of bucket heads
};
