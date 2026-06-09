#include "amni_core/promptflow.h"
void amni_pfl_init(amni_pfl_t* p){ p->count=0u; p->ran=0u; p->rejected_parent_pending=0u; }
uint32_t amni_pfl_add(amni_pfl_t* p, uint32_t node_id, uint32_t parent_id){
  if(p->count>=AMNI_PFL_MAX) return 0u;
  p->n[p->count].node_id=node_id; p->n[p->count].parent_id=parent_id; p->n[p->count].executed=0u; ++p->count; return 1u;
}
static uint32_t amni_pfl_parent_ok(amni_pfl_t* p, uint32_t parent_id){
  if(parent_id==0u) return 1u;
  for(uint32_t i=0u;i<p->count;++i){ if(p->n[i].node_id==parent_id) return p->n[i].executed; }
  return 0u;
}
uint32_t amni_pfl_run(amni_pfl_t* p, uint32_t node_id){
  for(uint32_t i=0u;i<p->count;++i){
    if(p->n[i].node_id==node_id){
      return amni_pfl_parent_ok(p, p->n[i].parent_id) ? (p->n[i].executed=1u, ++p->ran, 1u) : (++p->rejected_parent_pending, 0u);
    }
  }
  ++p->rejected_parent_pending; return 0u;
}
