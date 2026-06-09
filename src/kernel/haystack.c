#include "amni_core/haystack.h"
static uint32_t amhs_has(amni_hs_t* h, uint32_t id){ for(uint32_t i=0u;i<h->n_comps;++i) if(h->comps[i].id==id) return 1u; return 0u; }
void amni_hs_init(amni_hs_t* h){ h->n_comps=0u; h->n_edges=0u; h->runs=0u; h->rejected_component_missing=0u; }
uint32_t amni_hs_add_component(amni_hs_t* h, uint32_t id){
  if(h->n_comps>=AMNI_HS_MAX_COMPONENTS) return 0u;
  h->comps[h->n_comps++].id=id; return 1u;
}
uint32_t amni_hs_connect(amni_hs_t* h, uint32_t from, uint32_t to){
  if(!amhs_has(h,from)||!amhs_has(h,to)){ ++h->rejected_component_missing; return 0u; }
  if(h->n_edges>=AMNI_HS_MAX_EDGES) return 0u;
  amni_hs_edge_t* e=&h->edges[h->n_edges++]; e->from=from; e->to=to; return 1u;
}
uint32_t amni_hs_run(amni_hs_t* h){
  for(uint32_t i=0u;i<h->n_edges;++i){
    if(!amhs_has(h,h->edges[i].from)||!amhs_has(h,h->edges[i].to)){ ++h->rejected_component_missing; return 0u; }
  }
  ++h->runs; return 1u;
}
