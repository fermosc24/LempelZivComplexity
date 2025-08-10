#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Suffix Automaton using a global edge pool (linked lists per state).
   This avoids per-state realloc and is robust across platforms. */

typedef struct {
    int a;      // symbol
    int to;     // destination state
    int next;   // next edge index in state's adjacency (-1 if none)
} sam_edge_t;

typedef struct {
    int link;   // suffix link
    int len;    // max length for this state
    int head;   // head edge index in edge pool (-1 if none)
} sam_state_t;

typedef struct {
    sam_state_t *st;
    int st_sz, st_cap;

    sam_edge_t *edges;
    int e_sz, e_cap;

    int last;   // active state
} sam_t;

int  sam_init(sam_t *sam, int reserve_states);
void sam_free(sam_t *sam);
int  sam_go(const sam_t *sam, int v, int a);          // next state or -1
int  sam_set_edge(sam_t *sam, int v, int a, int to);  // ensure edge
int  sam_extend(sam_t *sam, int a);                   // extend by symbol

#ifdef __cplusplus
}
#endif

