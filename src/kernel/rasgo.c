#include "amni_core/rasgo.h"
void amni_rg_init(amni_rg_t* r){ r->n=0u; r->applied=0u; r->rejected_xform_drift=0u; }
uint32_t amni_rg_pin(amni_rg_t* r, uint32_t xform_id, uint32_t code_hash){
  if(r->n>=AMNI_RG_MAX) return 0u;
  r->x[r->n].xform_id=xform_id; r->x[r->n].code_hash=code_hash; ++r->n; return 1u;
}
uint32_t amni_rg_apply(amni_rg_t* r, uint32_t xform_id, uint32_t observed_hash){
  for(uint32_t i=0u;i<r->n;++i){
    if(r->x[i].xform_id==xform_id){
      return (r->x[i].code_hash==observed_hash) ? (++r->applied, 1u) : (++r->rejected_xform_drift, 0u);
    }
  }
  ++r->rejected_xform_drift; return 0u;
}
