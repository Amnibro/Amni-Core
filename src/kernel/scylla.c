#include "amni_core/scylla.h"
void amni_scylla_init(amni_scylla_t* s){ s->n_vnodes=0u; s->routed=0u; s->rejected_out_of_range=0u; }
uint32_t amni_scylla_assign(amni_scylla_t* s, uint32_t token_start, uint32_t token_end, uint32_t node_id){
  if(s->n_vnodes>=AMNI_SCYLLA_MAX_VNODES) return 0u;
  s->vnodes[s->n_vnodes].token_start=token_start; s->vnodes[s->n_vnodes].token_end=token_end; s->vnodes[s->n_vnodes].node_id=node_id; ++s->n_vnodes; return 1u;
}
uint32_t amni_scylla_route(amni_scylla_t* s, uint32_t token){
  for(uint32_t i=0u;i<s->n_vnodes;++i) if(token>=s->vnodes[i].token_start && token<s->vnodes[i].token_end){ ++s->routed; return s->vnodes[i].node_id; }
  ++s->rejected_out_of_range; return 0u;
}
