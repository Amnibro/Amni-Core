#include "amni_core/m3.h"
void amni_m3_init(amni_m3_t* m){ m->n=0u; m->rolled=0u; m->rejected_resolution_mismatch=0u; }
uint32_t amni_m3_add(amni_m3_t* m, uint32_t shard_id, uint32_t rollup_resolution){
  if(m->n>=AMNI_M3_MAX || rollup_resolution==0u) return 0u;
  m->s[m->n].shard_id=shard_id; m->s[m->n].rollup_resolution=rollup_resolution; m->s[m->n].points=0u; ++m->n; return 1u;
}
uint32_t amni_m3_rollup(amni_m3_t* m, uint32_t shard_id, uint32_t resolution){
  for(uint32_t k=0u;k<m->n;++k){
    if(m->s[k].shard_id==shard_id){
      if(resolution!=m->s[k].rollup_resolution){ ++m->rejected_resolution_mismatch; return 0u; }
      ++m->s[k].points; ++m->rolled; return 1u;
    }
  }
  ++m->rejected_resolution_mismatch; return 0u;
}
