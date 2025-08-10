#include "sam.h"
#include <stdlib.h>
#include <string.h>
#include <assert.h>

static int ensure_states(sam_t *sam, int need) {
    if (sam->st_cap >= need) return 1;
    int ncap = sam->st_cap ? sam->st_cap * 2 : 8;
    if (ncap < need) ncap = need;
    sam_state_t *nst = (sam_state_t*)realloc(sam->st, (size_t)ncap * sizeof(sam_state_t));
    if (!nst) return 0;
    memset(nst + sam->st_cap, 0, (size_t)(ncap - sam->st_cap) * sizeof(sam_state_t));
    sam->st = nst;
    sam->st_cap = ncap;
    return 1;
}

static int ensure_edges(sam_t *sam, int need) {
    if (sam->e_cap >= need) return 1;
    int ncap = sam->e_cap ? sam->e_cap * 2 : 16;
    if (ncap < need) ncap = need;
    sam_edge_t *ne = (sam_edge_t*)realloc(sam->edges, (size_t)ncap * sizeof(sam_edge_t));
    if (!ne) return 0;
    sam->edges = ne;
    sam->e_cap = ncap;
    return 1;
}

static int new_state(sam_t *sam) {
    if (!ensure_states(sam, sam->st_sz + 1)) return -1;
    int id = sam->st_sz++;
    sam->st[id].link = -1;
    sam->st[id].len  = 0;
    sam->st[id].head = -1;
    return id;
}

int sam_init(sam_t *sam, int reserve_states) {
    sam->st = NULL; sam->st_sz = 0; sam->st_cap = 0;
    sam->edges = NULL; sam->e_sz = 0; sam->e_cap = 0;
    if (!ensure_states(sam, reserve_states > 0 ? reserve_states : 8)) return 0;
    if (!ensure_edges(sam, 16)) { free(sam->st); sam->st=NULL; return 0; }
    sam->st_sz = 1;               // start state
    sam->st[0].link = -1;
    sam->st[0].len  = 0;
    sam->st[0].head = -1;
    sam->last = 0;
    return 1;
}

void sam_free(sam_t *sam) {
    if (!sam) return;
    free(sam->st);    sam->st = NULL;   sam->st_sz = sam->st_cap = 0;
    free(sam->edges); sam->edges = NULL; sam->e_sz = sam->e_cap = 0;
    sam->last = 0;
}

static int edge_find(const sam_t *sam, int v, int a) {
    for (int e = sam->st[v].head; e != -1; e = sam->edges[e].next) {
        if (sam->edges[e].a == a) return e;
    }
    return -1;
}

int sam_go(const sam_t *sam, int v, int a) {
    int e = edge_find(sam, v, a);
    return (e == -1) ? -1 : sam->edges[e].to;
}

static int edge_prepend(sam_t *sam, int v, int a, int to) {
    if (!ensure_edges(sam, sam->e_sz + 1)) return 0;
    int e = sam->e_sz++;
    sam->edges[e].a = a;
    sam->edges[e].to = to;
    sam->edges[e].next = sam->st[v].head;
    sam->st[v].head = e;
    return 1;
}

int sam_set_edge(sam_t *sam, int v, int a, int to) {
    int e = edge_find(sam, v, a);
    if (e != -1) { sam->edges[e].to = to; return 1; }
    return edge_prepend(sam, v, a, to);
}

static int clone_edges(sam_t *sam, int from, int to_state) {
    for (int e = sam->st[from].head; e != -1; e = sam->edges[e].next) {
        if (!edge_prepend(sam, to_state, sam->edges[e].a, sam->edges[e].to)) return 0;
    }
    return 1;
}

int sam_extend(sam_t *sam, int a) {
    int cur = new_state(sam);
    if (cur < 0) return -1;
    sam->st[cur].len = sam->st[sam->last].len + 1;

    int p = sam->last;
    while (p != -1 && sam_go(sam, p, a) == -1) {
        if (!sam_set_edge(sam, p, a, cur)) return -1;
        p = sam->st[p].link;
    }

    if (p == -1) {
        sam->st[cur].link = 0;
    } else {
        int q = sam_go(sam, p, a);
        if (sam->st[p].len + 1 == sam->st[q].len) {
            sam->st[cur].link = q;
        } else {
            int clone = new_state(sam);
            if (clone < 0) return -1;
            sam->st[clone].len  = sam->st[p].len + 1;
            sam->st[clone].link = sam->st[q].link;
            sam->st[clone].head = -1;
            if (!clone_edges(sam, q, clone)) return -1;

            while (p != -1 && sam_go(sam, p, a) == q) {
                int e = edge_find(sam, p, a);
                assert(e != -1);
                sam->edges[e].to = clone;
                p = sam->st[p].link;
            }
            sam->st[q].link   = clone;
            sam->st[cur].link = clone;
        }
    }
    sam->last = cur;
    return cur;
}

