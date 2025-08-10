#include "trie.h"
#include <stdlib.h>
#include <string.h>

static int ensure_nodes(trie_t *t, int need) {
    if (t->cap >= need) return 1;
    int ncap = t->cap ? t->cap * 2 : 8;
    if (ncap < need) ncap = need;
    trie_node_t *nn = (trie_node_t*)realloc(t->nodes, (size_t)ncap * sizeof(trie_node_t));
    if (!nn) return 0;
    // zero-init new tail
    memset(nn + t->cap, 0, (size_t)(ncap - t->cap) * sizeof(trie_node_t));
    t->nodes = nn;
    t->cap = ncap;
    return 1;
}

static int ensure_edges(trie_t *t, int need) {
    if (t->e_cap >= need) return 1;
    int ncap = t->e_cap ? t->e_cap * 2 : 16;
    if (ncap < need) ncap = need;
    trie_edge_t *ne = (trie_edge_t*)realloc(t->edges, (size_t)ncap * sizeof(trie_edge_t));
    if (!ne) return 0;
    t->edges = ne;
    t->e_cap = ncap;
    return 1;
}

int trie_init(trie_t *t, int reserve_nodes) {
    t->nodes = NULL; t->sz = 0; t->cap = 0;
    t->edges = NULL; t->e_sz = 0; t->e_cap = 0;
    if (!ensure_nodes(t, reserve_nodes > 0 ? reserve_nodes : 8)) return 0;
    if (!ensure_edges(t, 16)) { free(t->nodes); t->nodes=NULL; t->cap=t->sz=0; return 0; }

    // root = 0
    t->sz = 1;
    t->nodes[0].head = -1;
    return 1;
}

void trie_free(trie_t *t) {
    if (!t) return;
    free(t->nodes); t->nodes = NULL; t->sz = t->cap = 0;
    free(t->edges); t->edges = NULL; t->e_sz = t->e_cap = 0;
}

int trie_new_node(trie_t *t) {
    if (!ensure_nodes(t, t->sz + 1)) return -1;
    int id = t->sz++;
    t->nodes[id].head = -1;
    return id;
}

static int edge_find(const trie_t *t, int v, int a) {
    for (int e = t->nodes[v].head; e != -1; e = t->edges[e].next) {
        if (t->edges[e].a == a) return e;
    }
    return -1;
}

int trie_child(const trie_t *t, int v, int a) {
    int e = edge_find(t, v, a);
    return (e == -1) ? -1 : t->edges[e].to;
}

static int edge_prepend(trie_t *t, int v, int a, int to) {
    if (!ensure_edges(t, t->e_sz + 1)) return 0;
    int e = t->e_sz++;
    t->edges[e].a = a;
    t->edges[e].to = to;
    t->edges[e].next = t->nodes[v].head;
    t->nodes[v].head = e;
    return 1;
}

int trie_add_child(trie_t *t, int v, int a, int c) {
    int e = edge_find(t, v, a);
    if (e != -1) { t->edges[e].to = c; return 1; }
    return edge_prepend(t, v, a, c);
}

