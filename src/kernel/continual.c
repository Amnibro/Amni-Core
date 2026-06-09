#include "amni_core/continual.h"
void amni_cnt_init(amni_cnt_t* c){ c->n=0u; c->healthy=0u; c->rejected_drift_exceeded=0u; }
uint32_t amni_cnt_register(amni_cnt_t* c, uint32_t model_id, uint32_t drift_threshold){
  if(c->n>=AMNI_CNT_MAX) return 0u;
  c->m[c->n].model_id=model_id; c->m[c->n].drift_threshold=drift_threshold; ++c->n; return 1u;
}
uint32_t amni_cnt_score(amni_cnt_t* c, uint32_t model_id, uint32_t observed_drift){
  for(uint32_t i=0u;i<c->n;++i){
    if(c->m[i].model_id==model_id){
      return (observed_drift<=c->m[i].drift_threshold) ? (++c->healthy, 1u) : (++c->rejected_drift_exceeded, 0u);
    }
  }
  ++c->rejected_drift_exceeded; return 0u;
}
