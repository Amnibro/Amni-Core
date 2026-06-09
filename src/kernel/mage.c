#include "amni_core/mage.h"
void amni_mg_init(amni_mg_t* m){ m->n=0u; m->ran=0u; m->rejected_upstream_pending=0u; }
uint32_t amni_mg_add(amni_mg_t* m, uint32_t block_id){
  if(m->n>=AMNI_MG_MAX) return 0u;
  m->b[m->n].block_id=block_id; m->b[m->n].executed=0u; ++m->n; return 1u;
}
uint32_t amni_mg_run(amni_mg_t* m, uint32_t block_id, uint32_t upstream_id){
  uint32_t upstream_done=(upstream_id==0u)?1u:0u;
  if(upstream_id!=0u){
    for(uint32_t i=0u;i<m->n;++i){ if(m->b[i].block_id==upstream_id && m->b[i].executed){ upstream_done=1u; break; } }
  }
  if(!upstream_done){ ++m->rejected_upstream_pending; return 0u; }
  for(uint32_t i=0u;i<m->n;++i){
    if(m->b[i].block_id==block_id){ m->b[i].executed=1u; ++m->ran; return 1u; }
  }
  ++m->rejected_upstream_pending; return 0u;
}
