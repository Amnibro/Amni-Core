#ifndef AMNI_CORE_KAFKA_STREAMS_H
#define AMNI_CORE_KAFKA_STREAMS_H
#include <stdint.h>
#define AMNI_KS_MAX_NODES 16u
#define AMNI_KS_MAX_EDGES 32u
typedef struct { uint32_t from; uint32_t to; } amni_ks_edge_t;
typedef struct { uint32_t nodes[AMNI_KS_MAX_NODES]; uint32_t n_nodes; amni_ks_edge_t edges[AMNI_KS_MAX_EDGES]; uint32_t n_edges; uint32_t processed; uint32_t rejected_topology_cycle; } amni_ks_t;
void amni_ks_init(amni_ks_t*);
uint32_t amni_ks_add_node(amni_ks_t*, uint32_t);
uint32_t amni_ks_add_edge(amni_ks_t*, uint32_t, uint32_t);
uint32_t amni_ks_process(amni_ks_t*, uint32_t);
#endif
