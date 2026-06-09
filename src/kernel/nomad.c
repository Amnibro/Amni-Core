#include "amni_core/nomad.h"
void amni_nomad_init(amni_nomad_t* n){ n->n_nodes=0u; n->allocated=0u; n->rejected_constraint_unmet=0u; }
uint32_t amni_nomad_register(amni_nomad_t* n, uint32_t node_id, uint32_t capabilities){
  if(n->n_nodes>=AMNI_NOMAD_MAX_NODES) return 0u;
  n->nodes[n->n_nodes].node_id=node_id; n->nodes[n->n_nodes].capabilities=capabilities; ++n->n_nodes; return 1u;
}
uint32_t amni_nomad_alloc(amni_nomad_t* n, uint32_t node_id, uint32_t required){
  for(uint32_t i=0u;i<n->n_nodes;++i) if(n->nodes[i].node_id==node_id){
    if((n->nodes[i].capabilities & required)!=required){ ++n->rejected_constraint_unmet; return 0u; }
    ++n->allocated; return 1u;
  }
  ++n->rejected_constraint_unmet; return 0u;
}
