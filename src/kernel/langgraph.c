#include "amni_core/langgraph.h"
static uint32_t amlg_reaches(amni_lg_t* g, uint32_t cur, uint32_t target, uint32_t depth){
  if(cur==target) return 1u;
  if(depth>=AMNI_LG_MAX_NODES) return 0u;
  for(uint32_t i=0u;i<g->n_edges;++i) if(g->edges[i].from==cur)
    if(amlg_reaches(g,g->edges[i].to,target,depth+1u)) return 1u;
  return 0u;
}
void amni_lg_init(amni_lg_t* g){ g->n_nodes=0u; g->n_edges=0u; g->edges_added=0u; g->rejected_cycle=0u; }
uint32_t amni_lg_add_node(amni_lg_t* g, uint32_t id){
  if(g->n_nodes>=AMNI_LG_MAX_NODES) return 0u;
  g->nodes[g->n_nodes++].id=id; return 1u;
}
uint32_t amni_lg_add_edge(amni_lg_t* g, uint32_t from, uint32_t to){
  if(amlg_reaches(g,to,from,0u)){ ++g->rejected_cycle; return 0u; }
  if(g->n_edges>=AMNI_LG_MAX_EDGES) return 0u;
  amni_lg_edge_t* e=&g->edges[g->n_edges++]; e->from=from; e->to=to; ++g->edges_added; return 1u;
}
