#include "amni_core/meltano.h"
void amni_mlt_init(amni_mlt_t* m){ m->n=0u; m->extracted=0u; m->rejected_manifest_drift=0u; }
uint32_t amni_mlt_link(amni_mlt_t* m, uint32_t tap_id, uint32_t target_id, uint32_t manifest_hash){
  if(m->n>=AMNI_MLT_MAX) return 0u;
  m->p[m->n].tap_id=tap_id; m->p[m->n].target_id=target_id; m->p[m->n].manifest_hash=manifest_hash; ++m->n; return 1u;
}
uint32_t amni_mlt_extract(amni_mlt_t* m, uint32_t tap_id, uint32_t target_id, uint32_t observed_hash){
  for(uint32_t i=0u;i<m->n;++i){
    if(m->p[i].tap_id==tap_id && m->p[i].target_id==target_id){
      return (m->p[i].manifest_hash==observed_hash) ? (++m->extracted, 1u) : (++m->rejected_manifest_drift, 0u);
    }
  }
  ++m->rejected_manifest_drift; return 0u;
}
