#include "amni_core/comfyui.h"
static amni_comfy_node_t* amcomfy_find(amni_comfy_t* c, uint32_t id){ for(uint32_t i=0u;i<c->n_nodes;++i) if(c->nodes[i].id==id) return &c->nodes[i]; return 0; }
void amni_comfy_init(amni_comfy_t* c){ c->n_nodes=0u; c->n_edges=0u; c->executed=0u; c->rejected_node_unresolved=0u; }
uint32_t amni_comfy_add_node(amni_comfy_t* c, uint32_t id){
  if(c->n_nodes>=AMNI_COMFY_MAX_NODES) return 0u;
  amni_comfy_node_t* n=&c->nodes[c->n_nodes++]; n->id=id; n->resolved=0u; return 1u;
}
uint32_t amni_comfy_add_edge(amni_comfy_t* c, uint32_t from, uint32_t to){
  if(!amcomfy_find(c,from)||!amcomfy_find(c,to)) return 0u;
  if(c->n_edges>=AMNI_COMFY_MAX_EDGES) return 0u;
  amni_comfy_edge_t* e=&c->edges[c->n_edges++]; e->from=from; e->to=to; return 1u;
}
uint32_t amni_comfy_execute(amni_comfy_t* c, uint32_t id){
  amni_comfy_node_t* n=amcomfy_find(c,id); if(!n) return 0u;
  for(uint32_t i=0u;i<c->n_edges;++i) if(c->edges[i].to==id){
    amni_comfy_node_t* dep=amcomfy_find(c,c->edges[i].from);
    if(!dep||!dep->resolved){ ++c->rejected_node_unresolved; return 0u; }
  }
  n->resolved=1u; ++c->executed; return 1u;
}
