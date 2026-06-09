#ifndef AMNI_CORE_LANGGRAPH_H
#define AMNI_CORE_LANGGRAPH_H
#include <stdint.h>
#define AMNI_LG_MAX_NODES 16u
#define AMNI_LG_MAX_EDGES 16u
typedef struct { uint32_t id; } amni_lg_node_t;
typedef struct { uint32_t from; uint32_t to; } amni_lg_edge_t;
typedef struct { amni_lg_node_t nodes[AMNI_LG_MAX_NODES]; uint32_t n_nodes; amni_lg_edge_t edges[AMNI_LG_MAX_EDGES]; uint32_t n_edges; uint32_t edges_added; uint32_t rejected_cycle; } amni_lg_t;
void amni_lg_init(amni_lg_t*);
uint32_t amni_lg_add_node(amni_lg_t*, uint32_t);
uint32_t amni_lg_add_edge(amni_lg_t*, uint32_t, uint32_t);
#endif
