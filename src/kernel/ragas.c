#include "amni_core/ragas.h"
void amni_rgs_init(amni_rgs_t* r){ r->n=0u; r->accepted=0u; r->rejected_score_exceeded=0u; }
uint32_t amni_rgs_register(amni_rgs_t* r, uint32_t metric_id, uint32_t max_score){
  if(r->n>=AMNI_RGS_MAX) return 0u;
  r->m[r->n].metric_id=metric_id; r->m[r->n].max_score=max_score; ++r->n; return 1u;
}
uint32_t amni_rgs_score(amni_rgs_t* r, uint32_t metric_id, uint32_t observed_score){
  for(uint32_t i=0u;i<r->n;++i){
    if(r->m[i].metric_id==metric_id){
      return (observed_score<=r->m[i].max_score) ? (++r->accepted, 1u) : (++r->rejected_score_exceeded, 0u);
    }
  }
  ++r->rejected_score_exceeded; return 0u;
}
