#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int a;      // symbol
    int to;     // destination node
    int next;   // next edge index in adjacency list (-1 if none)
} trie_edge_t;

typedef struct {
    int head;   // head edge index in edge pool (-1 if none)
} trie_node_t;

typedef struct {
    trie_node_t *nodes;
    int sz, cap;

    trie_edge_t *edges;
    int e_sz, e_cap;
} trie_t;

int  trie_init(trie_t *t, int reserve_nodes);
void trie_free(trie_t *t);

int  trie_new_node(trie_t *t);                  // returns node id or -1
int  trie_child(const trie_t *t, int v, int a); // returns child node or -1
int  trie_add_child(trie_t *t, int v, int a, int c); // ensure v -a-> c exists

#ifdef __cplusplus
}
#endif

