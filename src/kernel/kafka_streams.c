#include "amni_core/kafka_streams.h"
static uint32_t amks_reaches(amni_ks_t* k, uint32_t from, uint32_t to){ if(from==to) return 1u; for(uint32_t i=0u;i<k->n_edges;++i) if(k->edges[i].from==from && amks_reaches(k,k->edges[i].to,to)) return 1u; return 0u; }
void amni_ks_init(amni_ks_t* k){ k->n_nodes=0u; k->n_edges=0u; k->processed=0u; k->rejected_topology_cycle=0u; }
uint32_t amni_ks_add_node(amni_ks_t* k, uint32_t id){ return (k->n_nodes>=AMNI_KS_MAX_NODES)?0u:(k->nodes[k->n_nodes++]=id,1u); }
uint32_t amni_ks_add_edge(amni_ks_t* k, uint32_t from, uint32_t to){
  if(k->n_edges>=AMNI_KS_MAX_EDGES) return 0u;
  if(amks_reaches(k,to,from)){ ++k->rejected_topology_cycle; return 0u; }
  k->edges[k->n_edges].from=from; k->edges[k->n_edges].to=to; ++k->n_edges; return 1u;
}
uint32_t amni_ks_process(amni_ks_t* k, uint32_t node){ for(uint32_t i=0u;i<k->n_nodes;++i) if(k->nodes[i]==node){ ++k->processed; return 1u; } return 0u; }
