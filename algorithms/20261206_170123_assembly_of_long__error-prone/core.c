#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#include "types.h"
#include "core.h"
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>

#define INITIAL_TABLE_SIZE 1024
#define LOAD_FACTOR 0.5

/* 2‑bit encoding: A=0, C=1, G=2, T=3 */
static uint8_t base_to_bits(char c)
{
    switch (c) {
        case 'A': case 'a': return 0;
        case 'C': case 'c': return 1;
        case 'G': case 'g': return 2;
        case 'T': case 't': return 3;
        default: return 0;   // treat unknown as A
    }
}

static char bits_to_base(uint8_t b)
{
    static const char map[4] = {'A','C','G','T'};
    return map[b & 0x3];
}

/* Encode k‑mer into 64‑bit integer (2 bits per base) */
static uint64_t encode_kmer(const char *seq, uint8_t k)
{
    uint64_t code = 0;
    for (uint8_t i = 0; i < k; ++i) {
        code = (code << 2) | (uint64_t)base_to_bits(seq[i]);
    }
    return code;
}

/* Decode k‑mer back to string (out must have space for k+1 chars) */
static void decode_kmer(uint64_t code, uint8_t k, char *out)
{
    for (int i = k - 1; i >= 0; --i) {
        out[i] = bits_to_base((uint8_t)(code & 0x3));
        code >>= 2;
    }
    out[k] = '\0';
}

/* Simple power‑of‑two hash */
static size_t hash_uint64(uint64_t x, size_t mask)
{
    x ^= x >> 33;
    x *= 0xff51afd7ed558ccdULL;
    x ^= x >> 33;
    x *= 0xc4ceb9fe1a85ec53ULL;
    x ^= x >> 33;
    return (size_t)(x & mask);
}

/* Allocate a new node */
static Node *node_new(uint64_t kmer)
{
    Node *n = (Node *)malloc(sizeof(Node));
    if (!n) return NULL;
    n->kmer = kmer;
    n->in_deg = n->out_deg = 0;
    n->out_edges = NULL;
    n->next = NULL;
    n->visited = false;
    return n;
}

/* Resize hash table when load factor exceeded */
static bool graph_resize(Graph *g)
{
    size_t new_size = g->size * 2;
    Node **new_table = (Node **)calloc(new_size, sizeof(Node *));
    if (!new_table) return false;
    size_t mask = new_size - 1;
    for (size_t i = 0; i < g->size; ++i) {
        Node *cur = g->table[i];
        while (cur) {
            Node *next = cur->next;
            size_t idx = hash_uint64(cur->kmer, mask);
            cur->next = new_table[idx];
            new_table[idx] = cur;
            cur = next;
        }
    }
    free(g->table);
    g->table = new_table;
    g->size = new_size;
    return true;
}

/* Retrieve existing node or create a new one */
static Node *graph_get_or_create_node(Graph *g, uint64_t kmer)
{
    size_t mask = g->size - 1;
    size_t idx = hash_uint64(kmer, mask);
    Node *cur = g->table[idx];
    while (cur) {
        if (cur->kmer == kmer) return cur;
        cur = cur->next;
    }
    /* not found → create */
    Node *n = node_new(kmer);
    if (!n) return NULL;
    n->next = g->table[idx];
    g->table[idx] = n;
    g->n_nodes++;
    if ((double)g->n_nodes / (double)g->size > LOAD_FACTOR) {
        if (!graph_resize(g)) {
            /* ignore resize failure – continue with higher load */
        }
    }
    return n;
}

/* Add or increment edge from src to dst */
static void add_edge(Node *src, Node *dst)
{
    Edge *e = src->out_edges;
    while (e) {
        if (e->target == dst) {
            e->count++;
            return;
        }
        e = e->next;
    }
    Edge *new_e = (Edge *)malloc(sizeof(Edge));
    assert(new_e);
    new_e->target = dst;
    new_e->count = 1;
    new_e->next = src->out_edges;
    src->out_edges = new_e;
    src->out_deg++;
    dst->in_deg++;
}

/* Public API --------------------------------------------------- */

Graph *graph_create(uint8_t k)
{
    assert(k > 0 && k <= 32);
    Graph *g = (Graph *)malloc(sizeof(Graph));
    if (!g) return NULL;
    g->k = k;
    g->size = INITIAL_TABLE_SIZE;
    g->n_nodes = 0;
    g->table = (Node **)calloc(g->size, sizeof(Node *));
    if (!g->table) {
        free(g);
        return NULL;
    }
    return g;
}

void graph_destroy(Graph *g)
{
    if (!g) return;
    for (size_t i = 0; i < g->size; ++i) {
        Node *cur = g->table[i];
        while (cur) {
            Node *next_node = cur->next;
            Edge *e = cur->out_edges;
            while (e) {
                Edge *next_edge = e->next;
                free(e);
                e = next_edge;
            }
            free(cur);
            cur = next_node;
        }
    }
    free(g->table);
    free(g);
}

/* Add a single read (string of A/C/G/T) */
bool graph_add_read(Graph *g, const char *read)
{
    size_t len = strlen(read);
    if (len < g->k) return false;
    for (size_t i = 0; i <= len - g->k; ++i) {
        uint64_t kmer = encode_kmer(read + i, g->k);
        Node *src = graph_get_or_create_node(g, kmer);
        if (!src) return false;
        if (i + 1 <= len - g->k) {
            uint64_t nxt = encode_kmer(read + i + 1, g->k);
            Node *dst = graph_get_or_create_node(g, nxt);
            if (!dst) return false;
            add_edge(src, dst);
        }
    }
    return true;
}

/* Simplify step – currently a no‑op (placeholder for future heuristics) */
void graph_simplify(Graph *g)
{
    (void)g; /* silence unused warning */
}

/* Assemble contigs by walking unambiguous paths */
char **graph_assemble(Graph *g, size_t *contig_count)
{
    size_t cap = 16;
    char **contigs = (char **)malloc(cap * sizeof(char *));
    assert(contigs);
    *contig_count = 0;

    /* Helper to start a walk from a node */
    for (size_t i = 0; i < g->size; ++i) {
        Node *n = g->table[i];
        while (n) {
            if (n->visited) { n = n->next; continue; }
            if (n->in_deg != 1 || n->out_deg != 1) {
                /* start a new contig from each outgoing edge */
                Edge *e = n->out_edges;
                while (e) {
                    /* Build contig */
                    size_t buf_cap = 256;
                    size_t buf_len = 0;
                    char *buf = (char *)malloc(buf_cap);
                    assert(buf);
                    char kmer_str[33];
                    decode_kmer(n->kmer, g->k, kmer_str);
                    size_t klen = g->k;
                    memcpy(buf, kmer_str, klen);
                    buf_len = klen;
                    Node *cur = e->target;
                    e->target->visited = true;
                    while (cur && cur->in_deg == 1 && cur->out_deg == 1) {
                        /* append last base of cur k‑mer */
                        char last_base = bits_to_base((uint8_t)(cur->kmer & 0x3));
                        if (buf_len + 1 >= buf_cap) {
                            buf_cap *= 2;
                            buf = (char *)realloc(buf, buf_cap);
                            assert(buf);
                        }
                        buf[buf_len++] = last_base;
                        /* move forward */
                        Edge *next_e = cur->out_edges;
                        cur->visited = true;
                        cur = (next_e) ? next_e->target : NULL;
                    }
                    /* null‑terminate */
                    if (buf_len + 1 >= buf_cap) {
                        buf = (char *)realloc(buf, buf_len + 2);
                        assert(buf);
                    }
                    buf[buf_len] = '\0';
                    /* store */
                    if (*contig_count >= cap) {
                        cap *= 2;
                        contigs = (char **)realloc(contigs, cap * sizeof(char *));
                        assert(contigs);
                    }
                    contigs[(*contig_count)++] = buf;
                    e = e->next;
                }
                n->visited = true;
            }
            n = n->next;
        }
    }

    /* Handle isolated cycles (no node with indegree!=1) */
    for (size_t i = 0; i < g->size; ++i) {
        Node *n = g->table[i];
        while (n) {
            if (!n->visited) {
                /* start from this node and walk until we return */
                size_t buf_cap = 256;
                size_t buf_len = 0;
                char *buf = (char *)malloc(buf_cap);
                assert(buf);
                char kmer_str[33];
                decode_kmer(n->kmer, g->k, kmer_str);
                memcpy(buf, kmer_str, g->k);
                buf_len = g->k;
                Node *cur = n;
                do {
                    Edge *e = cur->out_edges;
                    if (!e) break;
                    cur = e->target;
                    cur->visited = true;
                    char last_base = bits_to_base((uint8_t)(cur->kmer & 0x3));
                    if (buf_len + 1 >= buf_cap) {
                        buf_cap *= 2;
                        buf = (char *)realloc(buf, buf_cap);
                        assert(buf);
                    }
                    buf[buf_len++] = last_base;
                } while (cur != n);
                if (buf_len + 1 >= buf_cap) {
                    buf = (char *)realloc(buf, buf_len + 2);
                    assert(buf);
                }
                buf[buf_len] = '\0';
                if (*contig_count >= cap) {
                    cap *= 2;
                    contigs = (char **)realloc(contigs, cap * sizeof(char *));
                    assert(contigs);
                }
                contigs[(*contig_count)++] = buf;
            }
            n = n->next;
        }
    }

    return contigs;
}

void free_contigs(char **contigs, size_t count)
{
    for (size_t i = 0; i < count; ++i) {
        free(contigs[i]);
    }
    free(contigs);
}
